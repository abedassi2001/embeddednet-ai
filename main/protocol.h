#ifndef EMBEDDEDNET_PROTOCOL_H
#define EMBEDDEDNET_PROTOCOL_H

#include <stddef.h>

typedef struct {
    int led_on;
    unsigned command_count;
} device_state_t;

/* Returns the number of characters written, excluding '\0'. */
size_t protocol_handle(device_state_t *state, const char *command,
                       char *response, size_t response_size);

#endif
