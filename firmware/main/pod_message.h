#pragma once
#include <stdbool.h>

#define POD_MESSAGE_MAX 17 /* characters that fit between the two touch targets */

/* Screen wording for an internal status or fault code. Logs and recordings
 * keep the codes. A code without its own wording is returned unchanged. */
const char *pod_message(const char *code);
/* True for normal waiting states, which are not drawn as warnings. */
bool pod_message_quiet(const char *code);
