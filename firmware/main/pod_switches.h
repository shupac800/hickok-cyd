#pragma once

#include <stdbool.h>
#include <stdint.h>

#define POD_SWITCH_COUNT 8u

typedef enum {
    POD_SW_OFFLINE,
    POD_SW_OK,
    POD_SW_SDA_LOW,
    POD_SW_SCL_LOW,
    POD_SW_BOTH_LOW,
} pod_switches_status_t;

typedef struct {
    pod_switches_status_t status;
    uint8_t raw;          /* PCF8574 port order, valid only for POD_SW_OK. */
    uint8_t pressed_mask; /* Bit i = 1 when switch i (P1..P7) opto is blocked. */
} pod_switches_state_t;

void pod_switches_init(void);
pod_switches_state_t pod_switches_read(void);
const char *pod_switches_name(unsigned index);
