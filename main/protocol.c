
#include "protocol.h"

#include <stdio.h>
#include <string.h>

protocol_status_t protocol_handle(
    device_state_t *state,
    const char *command,
    char *response,
    size_t response_size,
    size_t *written
) {
    if (written != NULL) {
        *written = 0;
    }

    if (state == NULL || command == NULL ||
        response == NULL || written == NULL ||
        response_size == 0) {
        return PROTOCOL_INVALID_ARGUMENT;
    }

    const char *message = NULL;
    int next_led_state = state->led_on;

    if (strcmp(command, "PING") == 0) {
        message = "PONG\n";

    } else if (strcmp(command, "STATUS") == 0) {
        message = "STATUS: OK\n";

    } else if (strcmp(command, "LED_ON") == 0) {
        next_led_state = 1;
        message = "LED: ON\n";

    } else if (strcmp(command, "LED_OFF") == 0) {
        next_led_state = 0;
        message = "LED: OFF\n";

    } else if (strcmp(command, "GET_LED_STATE") == 0) {
        message = state->led_on ? "LED: ON\n" : "LED: OFF\n";

    } else if (strcmp(command, "GET_BUTTON_STATE") == 0) {
        message = state->button_pressed
            ? "BUTTON: PRESSED\n"
            : "BUTTON: RELEASED\n";

    } else {
        message = "UNKNOWN COMMAND\n";
    }

    size_t length = strlen(message);

    if (length >= response_size) {
        response[0] = '\0';
        return PROTOCOL_BUFFER_TOO_SMALL;
    }

    memcpy(response, message, length + 1);

    state->led_on = next_led_state;
    state->command_count++;

    *written = length;

    return PROTOCOL_OK;
}
