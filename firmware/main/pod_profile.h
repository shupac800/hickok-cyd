#pragma once
/* Rev A daughterboard is an explicit opt-in build, never inferred from an ADC
 * pedestal or an old FIL_LO calibration record. See GM-TAKEOFF-DECISION.md. */
#if defined(POD_A_CURRENT) && (defined(POD_OBSOLETE_INTERNAL) || defined(POD_INTEGRATED) || defined(POD_REV_B))
#error "POD_A_CURRENT requires the modified Rev A Pod and 2 ohm daughterboard"
#endif
#if defined(POD_INTEGRATED) || defined(POD_A_CURRENT)
#define POD_CURRENT_CHANNEL 3u
#endif
#ifdef POD_A_CURRENT
#define POD_CURRENT_GAIN (1000.0 / (2.0 * 8.2 * (100.0 / 150.0)))
#define POD_CURRENT_MAX_MA 125.0
#define POD_CURRENT_CAL_MAX_MA 110.0
#define POD_CURRENT_CAL_NOMINAL_MAX_MA 120.0
#define POD_CURRENT_OFFSET_MAX_MA 1.25
#define POD_CURRENT_CAL_NAMESPACE "pod_ip_a2ohm"
#define POD_TEST_PROFILE "RevA-2ohm"
#define POD_NET_PROFILE "rev-a-2ohm"
#define POD_VOLTAGE_CAL_NAMESPACE "pod_cal"
#else
#define POD_CURRENT_GAIN (1000.0 * 180.0 / (120.0 * 8.2 * 0.5))
#define POD_CURRENT_MAX_MA 500.0
#define POD_CURRENT_CAL_MAX_MA 410.0
#define POD_CURRENT_CAL_NOMINAL_MAX_MA 425.0
#define POD_CURRENT_OFFSET_MAX_MA 5.0
#define POD_CURRENT_CAL_NAMESPACE "pod_cal_revb_l0"
#define POD_TEST_PROFILE "Rev B"
#define POD_NET_PROFILE "rev-b"
#define POD_VOLTAGE_CAL_NAMESPACE "pod_cal_revb_l0"
#endif
#if defined(POD_REV_B) || defined(POD_A_CURRENT)
#define POD_COMPUTED_GM 1
#endif
