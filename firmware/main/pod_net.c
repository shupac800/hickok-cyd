#define POD_NET_NO_REDIRECT
#include "pod_net.h"
#include <errno.h>
#include <stdarg.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>
#include "esp_event.h"
#include "esp_app_desc.h"
#include "pod_profile.h"
#include "esp_netif.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/message_buffer.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "lwip/sockets.h"
#include "nvs.h"

#define TCP_PORT 5390
#define UDP_PORT 5391
#define NVS_SPACE "pod_net"
#define LINE_MAX_LEN 768

typedef struct {
    char kind;
    uint8_t buttons;
    unsigned count;
    uint32_t sequence;
    int64_t start_us;
    double hz;
    pod_net_slot_t slots[POD_NET_SLOTS];
    uint32_t first_us[POD_NET_SLOTS];
    uint16_t step_us[POD_NET_SLOTS][POD_NET_SAMPLES], code[POD_NET_SLOTS][POD_NET_SAMPLES];
} wave_t;

static wave_t *waves[2];         /* mains and DC windows; heap, allocated once */
static atomic_bool wave_full[2];
static atomic_bool client_up, have_ip;
static atomic_uint dropped_waves, dropped_lines;
static MessageBufferHandle_t lines;
static SemaphoreHandle_t line_lock;

bool pod_net_connected(void) { return atomic_load(&client_up); }

int pod_net_printf(const char *format, ...)
{
    static char text[LINE_MAX_LEN]; /* callers have small stacks */
    va_list args;
    va_start(args, format);
    int n;
    if (!line_lock) {
        n = vprintf(format, args);
    } else {
        xSemaphoreTake(line_lock, portMAX_DELAY);
        n = vsnprintf(text, sizeof(text), format, args);
        /* The UART costs 87 us a byte. Use it only when nobody is listening. */
        if (!pod_net_connected()) fputs(text, stdout);
        else if (n > 0 && !xMessageBufferSend(lines, text, strlen(text), 0)) atomic_fetch_add(&dropped_lines, 1);
        xSemaphoreGive(line_lock);
    }
    va_end(args);
    return n;
}

void pod_net_wave(char kind, int64_t start_us, double hz, uint8_t buttons, unsigned count,
                  const pod_net_slot_t slots[POD_NET_SLOTS],
                  const pod_line_sample_t samples[POD_NET_SLOTS][POD_NET_SAMPLES])
{
    static uint32_t sequence;
    ++sequence;
    const unsigned which = kind != 'M';
    wave_t *w = waves[which];
    if (!w || !pod_net_connected() || count > POD_NET_SAMPLES) return;
    if (atomic_load(&wave_full[which])) { atomic_fetch_add(&dropped_waves, 1); return; }
    w->kind = kind; w->buttons = buttons; w->count = count; w->sequence = sequence;
    w->start_us = start_us; w->hz = hz;
    memcpy(w->slots, slots, sizeof(w->slots));
    for (unsigned s = 0; s < POD_NET_SLOTS; ++s) {
        if (slots[s].channel < 0) continue;
        w->first_us[s] = samples[s][0].at_us;
        for (unsigned k = 0; k < count; ++k) {
            const uint32_t step = k ? samples[s][k].at_us - samples[s][k-1].at_us : 0;
            w->step_us[s][k] = step > 65535 ? 65535 : step;
            w->code[s][k] = samples[s][k].code;
        }
    }
    atomic_store(&wave_full[which], true);
}

static bool send_all(int fd, const char *data, size_t length)
{
    while (length) {
        const int n = send(fd, data, length, 0);
        if (n <= 0) return false; /* includes the send timeout */
        data += n;
        length -= n;
    }
    return true;
}

/* W kind sequence start_us hz buttons count
 * S channel zero per_code offset first_us unit then 7 hex digits per sample. */
static bool send_wave(int fd, const wave_t *w)
{
    static char out[7 * POD_NET_SAMPLES + 160];
    static const char hex[] = "0123456789abcdef";
    int n = snprintf(out, sizeof(out), "W %c %lu %lld %.6f %u %u\n", w->kind, (unsigned long)w->sequence,
                     (long long)w->start_us, w->hz, w->buttons, w->count);
    if (!send_all(fd, out, n)) return false;
    for (unsigned s = 0; s < POD_NET_SLOTS; ++s) {
        if (w->slots[s].channel < 0) continue;
        n = snprintf(out, 150, "S %d %.6g %.9g %.9g %lu %s ", w->slots[s].channel, w->slots[s].zero_code,
                     w->slots[s].per_code, w->slots[s].offset, (unsigned long)w->first_us[s], w->slots[s].unit);
        for (unsigned k = 0; k < w->count; ++k) {
            const unsigned t = w->step_us[s][k], c = w->code[s][k];
            for (int shift = 12; shift >= 0; shift -= 4) out[n++] = hex[(t >> shift) & 15];
            for (int shift = 8; shift >= 0; shift -= 4) out[n++] = hex[(c >> shift) & 15];
        }
        out[n++] = '\n';
        if (!send_all(fd, out, n)) return false;
    }
    return send_all(fd, "E\n", 2);
}

static void serve(int fd)
{
    static char line[LINE_MAX_LEN + 2];
    const struct timeval limit = {.tv_sec = 3};
    const int yes = 1;
    setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &limit, sizeof(limit));
    setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &yes, sizeof(yes));
    xMessageBufferReset(lines);
    atomic_store(&wave_full[0], false);
    atomic_store(&wave_full[1], false);
    int n = snprintf(line, sizeof(line), "H hickok-cyd 2 profile=%s firmware=%s heap=%lu\n",
                     POD_NET_PROFILE, esp_app_get_description()->version, (unsigned long)esp_get_free_heap_size());
    if (!send_all(fd, line, n)) return;
    atomic_store(&client_up, true);
    int64_t status_at = 0;
    for (;;) {
        bool ok = true;
        line[0] = 'L';
        line[1] = ' ';
        const size_t got = xMessageBufferReceive(lines, line + 2, LINE_MAX_LEN - 1, pdMS_TO_TICKS(10));
        if (got) {
            size_t length = got + 2;
            if (line[length-1] != '\n') line[length++] = '\n';
            ok = send_all(fd, line, length);
        }
        for (unsigned i = 0; ok && i < 2; ++i) if (atomic_load(&wave_full[i])) {
            ok = send_wave(fd, waves[i]);
            atomic_store(&wave_full[i], false);
        }
        if (ok && esp_timer_get_time() >= status_at) {
            wifi_ap_record_t ap = {0};
            esp_wifi_sta_get_ap_info(&ap);
            n = snprintf(line, sizeof(line), "N rssi=%d heap=%lu min_heap=%lu dropped_waves=%u dropped_lines=%u\n", ap.rssi,
                         (unsigned long)esp_get_free_heap_size(), (unsigned long)esp_get_minimum_free_heap_size(),
                         atomic_load(&dropped_waves), atomic_load(&dropped_lines));
            ok = send_all(fd, line, n);
            status_at = esp_timer_get_time() + 2000000;
        }
        char ignored[16]; /* read only to notice a closed connection */
        const int r = recv(fd, ignored, sizeof(ignored), MSG_DONTWAIT);
        if (!ok || r == 0 || (r < 0 && errno != EAGAIN && errno != EWOULDBLOCK)) break;
    }
    atomic_store(&client_up, false);
}

static void on_event(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    (void)arg;
    if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
        const ip_event_got_ip_t *got = data;
        printf("POD WIFI | connected | " IPSTR " port %u\n", IP2STR(&got->ip_info.ip), TCP_PORT);
        atomic_store(&have_ip, true);
    } else if (base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED) {
        const wifi_event_sta_disconnected_t *lost = data;
        printf("POD WIFI | not connected | reason %u\n", lost->reason);
        atomic_store(&have_ip, false);
    }
}

static bool unhex(const char *in, size_t digits, char *out, size_t room)
{
    if (digits % 2 || digits / 2 >= room) return false;
    for (size_t i = 0; i < digits; ++i) {
        const char c = in[i];
        const int v = c >= '0' && c <= '9' ? c-'0' : c >= 'a' && c <= 'f' ? c-'a'+10 : -1;
        if (v < 0) return false;
        out[i/2] = i % 2 ? (char)(out[i/2] | v) : (char)(v << 4);
    }
    out[digits/2] = 0;
    return true;
}

/* "WIFI <ssid hex> <password hex>" on the USB UART only. Never echoed. */
static void poll_console(void)
{
    static char in[224];
    static size_t used;
    for (int c; (c = fgetc(stdin)) != EOF;) {
        if (c != '\n' && c != '\r') {
            if (used < sizeof(in)-1) in[used++] = (char)c; else used = 0;
            continue;
        }
        in[used] = 0;
        char *second = used > 5 && !strncmp(in, "WIFI ", 5) ? strchr(in + 5, ' ') : NULL;
        char ssid[33], password[65];
        if (second && second > in + 5 && unhex(in + 5, second-in-5, ssid, sizeof(ssid)) &&
            unhex(second + 1, strlen(second + 1), password, sizeof(password))) {
            nvs_handle_t store;
            esp_err_t err = nvs_open(NVS_SPACE, NVS_READWRITE, &store);
            if (err == ESP_OK) {
                err = nvs_set_str(store, "ssid", ssid);
                if (err == ESP_OK) err = nvs_set_str(store, "password", password);
                if (err == ESP_OK) err = nvs_commit(store);
                nvs_close(store);
            }
            memset(password, 0, sizeof(password));
            memset(in, 0, sizeof(in));
            printf("POD WIFI | settings %s\n", err == ESP_OK ? "SAVED, restarting" : esp_err_to_name(err));
            fflush(stdout);
            vTaskDelay(pdMS_TO_TICKS(200));
            if (err == ESP_OK) esp_restart();
        } else if (second) printf("POD WIFI | settings REJECTED\n");
        used = 0;
    }
    clearerr(stdin);
}

static bool load(const char *key, uint8_t *out, size_t room)
{
    nvs_handle_t store;
    if (nvs_open(NVS_SPACE, NVS_READONLY, &store) != ESP_OK) return false;
    char text[65] = "";
    size_t length = sizeof(text);
    const bool ok = nvs_get_str(store, key, text, &length) == ESP_OK && length - 1 <= room;
    if (ok) memcpy(out, text, length - 1);
    memset(text, 0, sizeof(text));
    nvs_close(store);
    return ok;
}

static void network(void *arg)
{
    (void)arg;
    wifi_config_t config = {0};
    const bool known = load("ssid", config.sta.ssid, sizeof(config.sta.ssid)) &&
                       load("password", config.sta.password, sizeof(config.sta.password));
    if (!known) {
        printf("POD WIFI | no settings; send them over USB\n");
        for (;;) { poll_console(); vTaskDelay(pdMS_TO_TICKS(5)); }
    }
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_t *station = esp_netif_create_default_wifi_sta();
    esp_netif_set_hostname(station, "hickok-cyd");
    wifi_init_config_t init = WIFI_INIT_CONFIG_DEFAULT();
    init.nvs_enable = 0; /* no flash writes, which would stall sampling */
    esp_err_t err = esp_wifi_init(&init);
    if (err != ESP_OK) {
        printf("POD WIFI | init failed: %s\n", esp_err_to_name(err));
        for (;;) { poll_console(); vTaskDelay(pdMS_TO_TICKS(5)); }
    }
    esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, on_event, NULL);
    esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, on_event, NULL);
    esp_wifi_set_storage(WIFI_STORAGE_RAM);
    esp_wifi_set_mode(WIFI_MODE_STA);
    esp_wifi_set_config(WIFI_IF_STA, &config);
    memset(config.sta.password, 0, sizeof(config.sta.password));
    esp_wifi_start();
    esp_wifi_set_max_tx_power(52); /* 13 dBm: smaller supply peaks on the CYD rail */
    esp_wifi_set_ps(WIFI_PS_NONE);

    const struct sockaddr_in here = {.sin_family = AF_INET, .sin_port = htons(TCP_PORT)};
    struct sockaddr_in udp_here = here;
    udp_here.sin_port = htons(UDP_PORT);
    const int tcp = socket(AF_INET, SOCK_STREAM, 0), udp = socket(AF_INET, SOCK_DGRAM, 0);
    const int yes = 1;
    setsockopt(tcp, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));
    if (bind(tcp, (const struct sockaddr *)&here, sizeof(here)) || listen(tcp, 1) ||
        bind(udp, (const struct sockaddr *)&udp_here, sizeof(udp_here))) printf("POD WIFI | port unavailable\n");
    fcntl(tcp, F_SETFL, O_NONBLOCK);
    int64_t retry_at = 0;
    for (;;) {
        poll_console();
        if (!atomic_load(&have_ip) && esp_timer_get_time() >= retry_at) {
            esp_wifi_connect();
            retry_at = esp_timer_get_time() + 8000000;
        }
        char ask[16];
        struct sockaddr_in from;
        socklen_t length = sizeof(from);
        const int n = recvfrom(udp, ask, sizeof(ask), MSG_DONTWAIT, (struct sockaddr *)&from, &length);
        if (n == 7 && !memcmp(ask, "HICKOK?", 7)) sendto(udp, "HICKOK-CYD 1", 12, 0, (struct sockaddr *)&from, length);
        const int client = accept(tcp, NULL, NULL);
        if (client >= 0) {
            serve(client);
            close(client);
        }
        vTaskDelay(pdMS_TO_TICKS(5));
    }
}

void pod_net_start(void)
{
    waves[0] = calloc(1, sizeof(wave_t));
    waves[1] = calloc(1, sizeof(wave_t));
    lines = xMessageBufferCreate(6144);
    SemaphoreHandle_t lock = xSemaphoreCreateMutex();
    if (!waves[0] || !waves[1] || !lines || !lock) {
        printf("POD WIFI | not enough memory\n");
        return;
    }
    line_lock = lock;
    /* Core 0, below the switch poll. Sampling owns core 1. */
    if (xTaskCreatePinnedToCore(network, "pod_net", 5120, NULL, 2, NULL, 0) != pdPASS)
        printf("POD WIFI | task failed\n");
}
