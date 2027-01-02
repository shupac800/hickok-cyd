#include "pod_message.h"
#include <stddef.h>
#include <string.h>

static const struct { const char *code, *text; } messages[] = {
    /* buttons and capture state */
    {"IDLE", "Press P4"},
    {"SETTLING", "Measuring..."},
    {"LIVE P4NL computed", "Live reading"},
    {"LIVE P4L computed", "Live, P4 locked"},
    {"HOLD provisional", "Reading held"},
    {"NO VALID CAPTURE", "No reading yet"},
    {"STALE CAPTURE", "Reading expired"},
    {"P4 UNLOCK: NO GM", "P4 lock released"},
    {"SWITCH FAULT", "Button cable?"},
    {"POLL GAP", "Buttons not read"},
    {"AMBIGUOUS BUTTONS", "Too many buttons"},
    {"TEST INHIBITED", "Testing paused"},
    /* gas test and buttons the Hickok meter reads by itself */
    {"P5 BASELINE", "Now add P6"},
    {"P5 FIRST REQUIRED", "Press P5 first"},
    {"GAS INCOMPLETE", "Gas test not done"},
    {"GAS DELTA READY", "Live gas reading"},
    {"GAS HOLD", "Gas reading held"},
    {"GAS BIAS INVALID", "No bias reading"},
    {"P1 PATH UNVERIF", "Use Hickok meter"},
    {"P2 PATH UNVERIF", "Use Hickok meter"},
    {"P3 PATH UNVERIF", "Use Hickok meter"},
    {"P7 PRIMARY ONLY", "Use Hickok meter"},
    /* measurement faults */
    {"NO IP WAVEFORM", "No signal"},
    {"NO MEASURABLE RESPONSE", "No response"},
    {"CURRENT PATH UNVERIFIED", "Path unverified"},
    {"IP CAL REQUIRED", "Not calibrated"},
    {"CAL REQD", "Not calibrated"},
    {"GM CAL REQUIRED", "Not calibrated"},
    {"LINE AC REQUIRED", "Line AC mode off"},
    {"INPUT INVALID", "See other boxes"},
    {"N/A: NO DRIVE", "No grid signal"},
    {"GRID DISTORTION", "Grid distortion"},
    {"INPUT OVERLOAD", "Signal too large"},
    {"SAMPLES/CLIP", "Bad samples"},
    {"MISSING SAMPLES", "Missing samples"},
    {"WINDOW MISMATCH", "Timing mismatch"},
    {"NO FREQUENCY", "No line frequency"},
    {"UNSTABLE", "Unsteady signal"},
    {"NO LINE", "No line signal"},
    {"BAD LINE", "Bad line signal"},
};

const char *pod_message(const char *code)
{
    if (!code) return "No reading yet";
    for (size_t i = 0; i < sizeof(messages)/sizeof(messages[0]); ++i)
        if (!strcmp(code, messages[i].code)) return messages[i].text;
    return code;
}

bool pod_message_quiet(const char *code)
{
    return code && (!strcmp(code, "IDLE") || !strcmp(code, "SETTLING"));
}
