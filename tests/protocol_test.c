#include <assert.h>
#include <string.h>
#include <stdio.h>
#include "protocol.h"

static void check(device_state_t *state, const char *cmd, const char *expected) {
    char result[64];
    size_t len = 0;

    protocol_status_t status = protocol_handle(
        state,
        cmd,
        result,
        sizeof result,
        &len
    );

assert(status == PROTOCOL_OK);
    assert(len == strlen(expected));
    assert(strcmp(result, expected) == 0);
}

int main(void) {
    device_state_t state = {0};
    check(&state, "PING", "PONG\n");
    check(&state, "LED_ON", "LED: ON\n");
    check(&state, "GET_LED_STATE", "LED: ON\n");
    check(&state, "LED_OFF", "LED: OFF\n");
    check(&state, "GET_LED_STATE", "LED: OFF\n");
    check(&state, "STATUS", "STATUS: OK\n");
    check(&state, "INVALID", "UNKNOWN COMMAND\n");
    assert(state.command_count == 7);
    puts("PASS: 7 command tests");
    return 0;
}
