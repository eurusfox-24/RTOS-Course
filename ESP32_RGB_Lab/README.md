# ESP32-S3 RGB LED and FreeRTOS Lab

This lab uses the onboard addressable RGB LED on the ESP32-S3-DevKitC-1 v1.1. The LED data line is GPIO 38. The final sketch starts with the personal pattern from Task D.

## Setup and serial check

1. In Arduino IDE 2.x, add the [Espressif Boards Manager URL](https://dl.espressif.com/dl/package_esp32_index.json) under **File → Preferences** and install **esp32 by Espressif Systems** in Boards Manager.
2. Select **ESP32S3 Dev Module** and the port that appears when the board is connected with a USB data cable. Enable **USB CDC On Boot** when using the board’s native USB port. Use the default disabled setting with the USB-to-UART port.
3. Upload [Serial_Sanity.ino](Serial_Sanity/Serial_Sanity.ino). Open **Serial Monitor** at **115200 baud** and press **EN** to restart the board if you missed the greeting. Expect `Hello from ESP32-S3` followed by a `tick` every 500 ms.
4. Upload [ESP32_RGB_Lab.ino](ESP32_RGB_Lab.ino) and reopen Serial Monitor at 115200 baud. Send one command at a time. The sketch applies a new command at the next LED step. Send `?` to show the commands again.

The sketch uses the ESP32 core’s `neopixelWrite()` API from the exercise. Recent 3.x cores mark it deprecated in favor of `rgbLedWrite()` and still compile it. The Adafruit NeoPixel library is listed in the lab setup and is optional for this sketch.

## RGB experiments

Each Serial Monitor line shows the elapsed time, the selected colour, the RGB values sent to the LED, and the requested hold time.

| Task | Command | Change and observed serial output |
| --- | --- | --- |
| Baseline | `r` | Red `(50, 0, 0)` for 1,000 ms, then off for 1,000 ms. The first two red timestamps were 1,999 ms apart. |
| A | `g`, `b`, then `w` | The board logged green `(0, 50, 0)`, blue `(0, 0, 50)`, then white `(50, 50, 50)`. Each mode alternated its colour with off, using the original 1,000 ms holds. |
| B | `f` | Both red blink delays were set to 250 ms. The first two red timestamps were 499 ms apart, about four times faster than the baseline. |
| C | `c` | Red → green → blue → off with 500 ms holds. The log showed all four states in order and the first repeat began after 1,999 ms. |
| D | `p` | Teal `(0, 45, 50)` for 350 ms, violet `(55, 0, 65)` for 600 ms, amber `(70, 30, 0)` for 250 ms, then off for 400 ms. The first repeat began after 1,599 ms. |

### Serial Monitor evidence

Both sketches were compiled and uploaded in Arduino IDE 2.3.10 with Espressif’s Arduino core 3.3.12. The results above come from the board’s Serial Monitor timestamps and reported LED commands.

![Arduino Serial Monitor showing the ESP32-S3 greeting and ticks at 115200 baud](images/serial-monitor.png)

## FreeRTOS timing and preemption

The LED task has priority 1 and the timing task has priority 2. Both run on core 1. The LED task normally calls `vTaskDelay(pdMS_TO_TICKS(...))` after updating the LED. The task is **Blocked** until the delay ends. It then becomes **Ready** and enters **Running** when the scheduler gives it CPU time.

Send `t` for the relative-delay test and `u` for the fixed-rate test. Each prints six starts from the higher-priority task. In both runs, the first `HIGH start` appeared 50 ms after `LOW work starts` and 70 ms before `LOW work ends`. The LED task was doing CPU work without yielding. When the timing task became Ready after its 50 ms delay, it preempted the LED task on the same core. The LED task could run again after the timing task blocked.

| Command | Delay method | Five measured start-to-start intervals |
| --- | --- | --- |
| `t` | `vTaskDelay()` waits 300 ms after the task finishes about 40 ms of work. | 339 ms each |
| `u` | `vTaskDelayUntil()` advances the scheduled wake tick by 300 ms each time. | 300 ms each |

Tick resolution and other scheduled work can introduce variation in the measured start times. A higher-priority task that stayed Ready continuously could starve the lower-priority task on the same core. Here the work windows are bounded and the tasks block between activations.

![Arduino Serial Monitor showing preemption and the relative-delay and fixed-rate measurements](images/freertos-timing.png)

## References

- [ESP32-S3-DevKitC-1 v1.1 board guide](https://documentation.espressif.com/esp-dev-kits/en/latest/esp32s3/esp32-s3-devkitc-1/user_guide_v1.1.html)
- [Espressif FreeRTOS scheduling and task APIs](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/system/freertos_idf.html)
