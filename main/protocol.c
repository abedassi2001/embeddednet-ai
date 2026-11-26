#include "protocol.h"
#include <stdio.h>
#include <string.h>

size_t protocol_handle(device_state_t *state, const char *command,
                       char *response, size_t capacity) {
    if (!state || !command || !response || capacity == 0) return 0;

    state->command_count++;
    const char *message;
    if (strcmp(command, "PING") == 0) {
        message = "PONG\n";
    } else if (strcmp(command, "STATUS") == 0) {
        message = "STATUS: OK\n";
    } else if (strcmp(command, "LED_ON") == 0) {
        state->led_on = 1;
        message = "LED: ON\n";
    } else if (strcmp(command, "LED_OFF") == 0) {
        state->led_on = 0;
        message = "LED: OFF\n";
    } else if (strcmp(command, "GET_LED_STATE") == 0) {
        message = state->led_on ? "LED: ON\n" : "LED: OFF\n";
    } else {
        message = "UNKNOWN COMMAND\n";
    }

    int length = snprintf(response, capacity, "%s", message);
    if (length < 0) return 0;
    if ((size_t)length >= capacity) return capacity - 1;
    return (size_t)length;
}
