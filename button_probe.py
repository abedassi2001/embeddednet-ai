
import time
import serial

with serial.serial_for_url(
    "rfc2217://localhost:4000",
    baudrate=115200,
    timeout=0.5
) as port:

    time.sleep(0.5)
    port.reset_input_buffer()

    print("Connected to ESP32")
    print("Click and hold the blue button in Wokwi.")
    print("Press Ctrl+C to stop.\n")

    last_state = None

    try:
        while True:
            port.write(b"GET_BUTTON_STATE\n")
            port.flush()

            for _ in range(3):
                response = port.readline().decode(
                    errors="replace"
                ).strip()

                if response.startswith("BUTTON:"):
                    break
            else:
                response = None

            if response and response != last_state:
                print(response, flush=True)
                last_state = response

            time.sleep(0.15)

    except KeyboardInterrupt:
        print("\nMonitoring stopped.")
