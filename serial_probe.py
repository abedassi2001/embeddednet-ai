
import serial
import time
commands = [
    ("PING", "PONG"),
    ("STATUS", "STATUS: OK"),
    ("LED_ON", "LED: ON"),
    ("GET_LED_STATE", "LED: ON"),
    ("LED_OFF", "LED: OFF"),
    ("GET_LED_STATE", "LED: OFF"),
]

with serial.serial_for_url(
    "rfc2217://localhost:4000",
    baudrate=115200,
    timeout=2,
) as port:

    print("Connected to simulated ESP32")

    for command, expected in commands:
        port.write((command + "\n").encode())
        port.flush()

        # Ignore unrelated startup or diagnostic lines
        for _ in range(10):
            response = port.readline().decode(
                errors="replace"
            ).strip()

            if response == expected:
                print(f"PASS: {command} -> {response}")
                if command == "LED_ON":
                    print("LED is ON — check Wokwi!")
                    time.sleep(5)
                break
        else:
            raise RuntimeError(
                f"No expected response for {command}"
            )
