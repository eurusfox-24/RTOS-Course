# Lecture 1 Lab 1

This lab uses the onboard RGB LED on GPIO 38 of the ESP32-S3-DevKitC-1 v1.1.

## Setup

1. In Arduino IDE 2.x, add the [Espressif board package URL](https://dl.espressif.com/dl/package_esp32_index.json) in File > Preferences. Install **esp32 by Espressif Systems** in Boards Manager.
2. Select **ESP32S3 Dev Module** and the board's USB port. Enable **USB CDC On Boot** for the native USB port. Leave it disabled for the USB-to-UART port.
3. Upload [Serial_Sanity.ino](Serial_Sanity/Serial_Sanity.ino) and open Serial Monitor at 115200 baud. Press EN if you missed the greeting. It prints a tick every 500 ms.
4. Upload [Lecture-1-Lab-1.ino](Lecture-1-Lab-1.ino) and send a command in Serial Monitor. Send `?` to list the commands. The sketch starts with the Task D pattern.

Both sketches ran on the board using Arduino IDE 2.3.10 and ESP32 core 3.3.12. The lab's `neopixelWrite()` compiled with a deprecation warning.

![Serial Monitor greeting and ticks at 115200 baud](images/serial-monitor.png)

## LED tests

| Command | What it does | Measured repeat |
| --- | --- | ---: |
| `r` | Red (50, 0, 0) for 1,000 ms, then off for 1,000 ms | 1,999 ms |
| `g`, `b`, `w` | Green (0, 50, 0), blue (0, 0, 50), or white (50, 50, 50). Each uses 1,000 ms on and 1,000 ms off. | |
| `f` | Red blink with 250 ms on and 250 ms off | 499 ms |
| `c` | Red, green, blue, off. Each step lasts 500 ms. | 1,999 ms |
| `p` | Teal (0, 45, 50) for 350 ms, violet (55, 0, 65) for 600 ms, amber (70, 30, 0) for 250 ms, then off for 400 ms. | 1,599 ms |

## FreeRTOS timing

The LED task has priority 1 and the timing task has priority 2. Both run on core 1. In each test, `HIGH start` appeared 50 ms into the LED task's work and 70 ms before it finished. The timing task became Ready and preempted the LED task. The LED task continued after the timing task went back to Blocked.

| Command | Delay | Five measured intervals between starts |
| --- | --- | --- |
| `t` | `vTaskDelay()` waits 300 ms after about 40 ms of work. | 339 ms each |
| `u` | `vTaskDelayUntil()` schedules each wake-up 300 ms after the previous target. | 300 ms each |

![Serial Monitor trace for preemption and both delay methods](images/freertos-timing.png)

- [ESP32-S3-DevKitC-1 v1.1 board guide](https://documentation.espressif.com/esp-dev-kits/en/latest/esp32s3/esp32-s3-devkitc-1/user_guide_v1.1.html)
- [Espressif FreeRTOS API](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/system/freertos_idf.html)
