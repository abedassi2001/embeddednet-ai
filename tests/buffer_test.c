
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "protocol.h"

int main(void) {
    device_state_t state = {0};
    char response[3];
    size_t written = 99;

    protocol_status_t status = protocol_handle(
        &state, "PING", response, sizeof(response), &written
    );

    assert(status == PROTOCOL_BUFFER_TOO_SMALL);
    assert(written == 0);
    assert(response[0] == '\0');
    assert(state.command_count == 0);

    // Check that a failed LED_ON does not modify the state.
    status = protocol_handle(
        &state, "LED_ON", response, sizeof(response), &written
    );

    assert(status == PROTOCOL_BUFFER_TOO_SMALL);
    assert(written == 0);
    assert(state.led_on == 0);
    assert(state.command_count == 0);

    // A sufficiently large buffer should work normally.
    char large_response[64];

    status = protocol_handle(
        &state, "LED_ON", large_response,
        sizeof(large_response), &written
    );

    assert(status == PROTOCOL_OK);
    assert(strcmp(large_response, "LED: ON\n") == 0);
    assert(written == strlen("LED: ON\n"));
    assert(state.led_on == 1);
    assert(state.command_count == 1);

    printf("PASS: Buffer handling and state safety\n");
    return 0;
}
