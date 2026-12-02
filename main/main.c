
#include <stdint.h>
#include <stddef.h>
#include <string.h>

#include "driver/uart.h"
#include "driver/gpio.h"
#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "protocol.h"

#define SERIAL_PORT UART_NUM_0
#define COMMAND_CAPACITY 64
#define LED_PIN GPIO_NUM_18
#define BUTTON_PIN GPIO_NUM_19

static void send_text(const char *text, size_t len) {
    uart_write_bytes(SERIAL_PORT, text, len);
}

void app_main(void) {
    const uart_config_t config = {
        .baud_rate = 115200,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };

    // Initialize UART
    ESP_ERROR_CHECK(uart_param_config(SERIAL_PORT, &config));
    ESP_ERROR_CHECK(uart_driver_install(SERIAL_PORT, 256, 0, 0, NULL, 0));

    // Configure LED output
    ESP_ERROR_CHECK(
        gpio_set_direction(LED_PIN, GPIO_MODE_OUTPUT)
    );
    ESP_ERROR_CHECK(
        gpio_set_level(LED_PIN, 0)
    );

    // Configure button input with internal pull-up
    ESP_ERROR_CHECK(
        gpio_set_direction(BUTTON_PIN, GPIO_MODE_INPUT)
    );
    ESP_ERROR_CHECK(
        gpio_set_pull_mode(BUTTON_PIN, GPIO_PULLUP_ONLY)
    );

    device_state_t state = {0};
    char command[COMMAND_CAPACITY];
    size_t used = 0;
    int overlong = 0;

    send_text(
        "EmbeddedNet firmware ready\n",
        sizeof("EmbeddedNet firmware ready\n") - 1
    );

    for (;;) {
        uint8_t byte = 0;

        int received = uart_read_bytes(
            SERIAL_PORT,
            &byte,
            1,
            pdMS_TO_TICKS(100)
        );

        if (received <= 0) {
            continue;
        }

        if (byte == '\r') {
            continue;
        }

        if (byte == '\n') {
            if (overlong) {
                const char error[] = "ERROR: COMMAND TOO LONG\n";
                send_text(error, sizeof(error) - 1);

            } else {
                command[used] = '\0';

                // Read current hardware button state
                // LOW means pressed
                state.button_pressed =
                    (gpio_get_level(BUTTON_PIN) == 0);

                char response[64];
                size_t length = 0;

                protocol_status_t status = protocol_handle(
                    &state,
                    command,
                    response,
                    sizeof(response),
                    &length
                );

                if (status == PROTOCOL_OK) {
                    if (strcmp(command, "LED_ON") == 0 ||
                        strcmp(command, "LED_OFF") == 0) {
                        ESP_ERROR_CHECK(
                            gpio_set_level(LED_PIN, state.led_on)
                        );
                    }

                    send_text(response, length);

                } else if (status == PROTOCOL_BUFFER_TOO_SMALL) {
                    const char error[] = "ERROR: RESPONSE TOO LONG\n";
                    send_text(error, sizeof(error) - 1);

                } else {
                    const char error[] = "ERROR: INVALID ARGUMENT\n";
                    send_text(error, sizeof(error) - 1);
                }
            }

            used = 0;
            overlong = 0;

        } else if (!overlong) {
            if (used < sizeof(command) - 1) {
                command[used++] = (char)byte;
            } else {
                overlong = 1;
            }
        }
    }
}
