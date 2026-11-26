# EmbeddedNet AI: ESP32 firmware starter

ESP-IDF C application with a newline-delimited UART command protocol. The command processor is portable C and has a native Linux unit test.

## First milestone: test in WSL (no ESP-IDF required)

```bash
cd firmware/esp32
gcc -std=c11 -Wall -Wextra -Werror -Imain main/protocol.c tests/protocol_test.c -o /tmp/embeddednet-protocol-test
/tmp/embeddednet-protocol-test
```

Expected: `PASS: 7 command tests`.

## Build real ESP32 firmware (ESP-IDF installation required)

From an ESP-IDF initialized shell:

```bash
cd firmware/esp32
idf.py set-target esp32
idf.py build
```

Wokwi CLI can use `build/flasher_args.json` to initialize simulation configuration, according to its docs. Wokwi CLI / IDE licensing or token requirements may apply. A simulated serial console is needed to type PING and receive PONG. The firmware hasn't been hardware- or simulator-tested by the author in this environment.

## Architecture

- `main/main.c`: UART receive and transmit (ESP-IDF)
- `main/protocol.c`: hardware-independent command parsing / LED state
- `tests/protocol_test.c`: C unit test running with GCC on Linux

## Messages

Send `PING\n`, `STATUS\n`, `LED_ON\n`, `LED_OFF\n`, or `GET_LED_STATE\n`. Replies are newline terminated.

`LED_ON/OFF` currently update *simulated state*, not a GPIO pin. GPIO control is the next milestone.

## Integration goal

Use Wokwi serial interface and bridge into the existing Python embedded-mcp server. This is not implemented yet. Do not claim that this currently controls Wokwi through MCP.
