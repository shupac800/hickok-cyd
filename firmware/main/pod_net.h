#pragma once
/* Optional read-only WiFi telemetry (-DPOD_WIFI=ON). One PC client at a time
 * receives the log lines and the raw sample windows. Nothing received over
 * the network changes the CYD: credentials are accepted only on the USB UART. */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include "pod_line.h"

#define POD_NET_SLOTS 4u
#define POD_NET_SAMPLES 400u
typedef struct {
    int channel;                 /* -1: slot not used */
    double zero_code, per_code, offset; /* value = (code - zero) * per_code + offset */
    const char *unit;            /* explicit source units in protocol 2 */
} pod_net_slot_t;

#ifdef POD_WIFI
void pod_net_start(void);        /* after NVS is up */
bool pod_net_connected(void);
/* Copy a finished window, or drop it if the last one is still being sent. */
void pod_net_wave(char kind, int64_t start_us, double hz, uint8_t buttons, unsigned count,
                  const pod_net_slot_t slots[POD_NET_SLOTS],
                  const pod_line_sample_t samples[POD_NET_SLOTS][POD_NET_SAMPLES]);
int pod_net_printf(const char *format, ...) __attribute__((format(printf, 1, 2)));
#ifndef POD_NET_NO_REDIRECT
#define printf(...) pod_net_printf(__VA_ARGS__)
#endif
#else
static inline void pod_net_start(void) {}
static inline bool pod_net_connected(void) { return false; }
#endif
