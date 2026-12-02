
#ifndef EMBEDDEDNET_PROTOCOL_H
#define EMBEDDEDNET_PROTOCOL_H

#include <stddef.h>

typedef struct {
    int led_on;
    int button_pressed;
    unsigned command_count;
} device_state_t;

typedef enum {
    PROTOCOL_OK,
    PROTOCOL_BUFFER_TOO_SMALL,
    PROTOCOL_INVALID_ARGUMENT
} protocol_status_t;

protocol_status_t protocol_handle(
    device_state_t *state,
    const char *command,
    char *response,
    size_t response_size,
    size_t *written
);

#endif
