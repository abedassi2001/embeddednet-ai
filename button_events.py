
import serial

with serial.serial_for_url(
    "rfc2217://localhost:4000",
    baudrate=115200,
    timeout=1
) as port:

    print("Connected to ESP32")
    print("Waiting for button interrupts...")
    print("Press the blue button in Wokwi.")
    print("Press Ctrl+C to stop.\n")

    try:
        while True:
            response = port.readline().decode(
                errors="replace"
            ).strip()

            if response.startswith("EVENT:"):
                print(response, flush=True)

    except KeyboardInterrupt:
        print("\nMonitoring stopped.")
