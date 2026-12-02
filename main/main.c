
#include <stdint.h>
#include <stddef.h>
#include <string.h>

#include "driver/uart.h"
#include "driver/gpio.h"
#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "protocol.h"

#define SERIAL_PORT UART_NUM_0
#define COMMAND_CAPACITY 64
#define LED_PIN GPIO_NUM_18
#define BUTTON_PIN GPIO_NUM_19

static QueueHandle_t button_queue = NULL;
static SemaphoreHandle_t serial_mutex = NULL;

// Safe UART output from multiple FreeRTOS tasks
static void send_text(const char *text, size_t len) {
    xSemaphoreTake(serial_mutex, portMAX_DELAY);
    uart_write_bytes(SERIAL_PORT, text, len);
    xSemaphoreGive(serial_mutex);
}

// GPIO interrupt service routine
// Keep this function short: no printing or blocking!
static void button_isr(void *arg) {
    (void)arg;

    uint32_t level = (uint32_t)gpio_get_level(BUTTON_PIN);
    BaseType_t should_yield = pdFALSE;

    xQueueSendFromISR(
        button_queue,
        &level,
        &should_yield
    );

    if (should_yield == pdTRUE) {
        portYIELD_FROM_ISR();
    }
}

// FreeRTOS task that handles button events
static void button_event_task(void *arg) {
    (void)arg;

    uint32_t level;
    int last_pressed = (gpio_get_level(BUTTON_PIN) == 0);

    for (;;) {
        if (xQueueReceive(
                button_queue,
                &level,
                portMAX_DELAY
            ) == pdTRUE) {

            int pressed = (level == 0);

            // Ignore duplicate states
            if (pressed == last_pressed) {
                continue;
            }

            last_pressed = pressed;

            const char *message = pressed
                ? "EVENT: BUTTON_PRESSED\n"
                : "EVENT: BUTTON_RELEASED\n";

            send_text(message, strlen(message));
        }
    }
}

void app_main(void) {
    // UART configuration
    const uart_config_t config = {
        .baud_rate = 115200,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };

    ESP_ERROR_CHECK(
        uart_param_config(SERIAL_PORT, &config)
    );

    ESP_ERROR_CHECK(
        uart_driver_install(SERIAL_PORT, 256, 0, 0, NULL, 0)
    );

    // Create mutex and interrupt event queue
    serial_mutex = xSemaphoreCreateMutex();
    button_queue = xQueueCreate(16, sizeof(uint32_t));

    if (serial_mutex == NULL || button_queue == NULL) {
        ESP_ERROR_CHECK(ESP_ERR_NO_MEM);
    }

    // Configure LED output
    ESP_ERROR_CHECK(
        gpio_set_direction(LED_PIN, GPIO_MODE_OUTPUT)
    );
    ESP_ERROR_CHECK(
        gpio_set_level(LED_PIN, 0)
    );

    // Configure button input and interrupts
    const gpio_config_t button_config = {
        .pin_bit_mask = (1ULL << BUTTON_PIN),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_ANYEDGE,
    };

    ESP_ERROR_CHECK(gpio_config(&button_config));

    // Start FreeRTOS button event task
    BaseType_t task_created = xTaskCreate(
        button_event_task,
        "button_events",
        3072,
        NULL,
        10,
        NULL
    );

    if (task_created != pdPASS) {
        ESP_ERROR_CHECK(ESP_ERR_NO_MEM);
    }

    // Install GPIO ISR service and register handler
    ESP_ERROR_CHECK(gpio_install_isr_service(0));

    ESP_ERROR_CHECK(
        gpio_isr_handler_add(
            BUTTON_PIN,
            button_isr,
            NULL
        )
    );

    device_state_t state = {0};
    char command[COMMAND_CAPACITY];
    size_t used = 0;
    int overlong = 0;

    send_text(
        "EmbeddedNet firmware ready\n",
        sizeof("EmbeddedNet firmware ready\n") - 1
    );

    // Existing UART command processing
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
                const char error[] =
                    "ERROR: COMMAND TOO LONG\n";

                send_text(error, sizeof(error) - 1);

            } else {
                command[used] = '\0';

                // Preserve GET_BUTTON_STATE command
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
                            gpio_set_level(
                                LED_PIN,
                                state.led_on
                            )
                        );
                    }

                    send_text(response, length);

                } else if (
                    status == PROTOCOL_BUFFER_TOO_SMALL
                ) {
                    const char error[] =
                        "ERROR: RESPONSE TOO LONG\n";

                    send_text(error, sizeof(error) - 1);

                } else {
                    const char error[] =
                        "ERROR: INVALID ARGUMENT\n";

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
