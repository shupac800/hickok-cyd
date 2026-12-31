#include "pod_message.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

/* Every quoted status/reason assigned in these files needs screen wording. */
static unsigned scan(const char *path, const char *const *keys)
{
    FILE *f = fopen(path, "rb");
    assert(f);
    static char line[4096];
    unsigned found = 0;
    while (fgets(line, sizeof(line), f)) {
        bool relevant = false;
        for (const char *const *k = keys; *k; ++k) relevant |= strstr(line, *k) != NULL;
        if (!relevant || strstr(line, "COMPUTED PROVISIONAL")) continue;
        for (char *p = strchr(line, '"'); p; ) {
            char *end = strchr(p+1, '"');
            if (!end) break;
            *end = 0;
            const char *text = pod_message(p+1);
            if (text == p+1) { printf("No wording for %s\n", text); assert(0); }
            assert(strlen(text) <= POD_MESSAGE_MAX);
            ++found;
            p = strchr(end+1, '"');
        }
    }
    fclose(f);
    return found;
}

int main(void)
{
    const char *const status[] = {"status = ", "fault = ", "(p4(old)", "m == TEST_P7 ?", "m == TEST_P2 ?", NULL};
    const char *const reason[] = {"reason = ", NULL};
    assert(scan("main/pod_test.c", status) >= 20);
    assert(scan("main/pod_gm.c", reason) >= 6);
    assert(!strcmp(pod_message("NO IP WAVEFORM"), "No signal"));
    assert(!strcmp(pod_message("SWITCH FAULT"), "Button cable?"));
    assert(!strcmp(pod_message("SPI ERROR"), "SPI ERROR"));
    assert(pod_message(NULL) && pod_message_quiet("IDLE") && !pod_message_quiet("SWITCH FAULT") && !pod_message_quiet(NULL));
    puts("pod_message: every button and Gm status has wording that fits the screen PASS");
    return 0;
}
