# Lecture 2 Lab 1

## Setup

The [sketch](Lecture-2-Lab-1.ino) ran on an ESP32-S3-DevKitC-1 v1.1 with the RGB LED on GPIO 38, Arduino IDE 2.3.10, ESP32 core 3.3.12, and Serial Monitor at 115200 baud. Task A prints `Task A alive` every 1,000 ms. Task B holds the red LED on for 500 ms and off for 500 ms. Both tasks run on core 1.

## Predictions and results

Only the priorities changed between the normal runs. Priority pairs are in A, B order. Times in the table are in milliseconds.

| Priorities | Prediction before testing | Serial Monitor readings | Match? |
| --- | --- | --- | --- |
| 1, 1 | Both tasks keep their timing. Either can run first when both are Ready. | A printed at 25,213, 26,213 and 27,213. B switched at 25,315, 25,815 and 26,315. | Yes. A printed every 1,000 ms and B switched every 500 ms. |
| 2, 1 | A can go first when both are Ready. B can still blink during A's delay. | A printed at 10,813 and 11,813. B switched at 11,194, 11,694 and 12,194. | Yes. The recorded intervals stayed at 1,000 ms and 500 ms. |
| 1, 2 | B can go first when both are Ready. A can still print during B's delays. | A printed at 1,514, 2,514 and 3,514. B switched at 1,514, 2,014 and 2,514. | Yes. The intervals stayed the same. |

## Starvation test

The prediction was that B would miss LED changes if A ran continuously at higher priority. After the normal tests, a separate sketch used priorities 2, 1. The `s` command gave A one 1,800 ms run without a delay. A used a clock check to limit how often it printed during that window.

## Task states

Task A was Running when it printed its message. Task B was Running when it changed the LED. A call to `vTaskDelay()` put the caller in the Blocked state. When the wait ended, the task became Ready. The scheduler could then let it run. Both tasks shared core 1, so if both were Ready, the scheduler could run the higher-priority task first. In the normal tests the measured intervals stayed at 1,000 ms and 500 ms. The priorities affected who could go first, and the delays still controlled when each task became Ready.

In the starvation test, B last logged `LED OFF` at 51,116 ms. A stayed runnable from 51,561 to 53,361 ms without calling a delay. B's delay expired during that window, so B could be Ready while A kept running at the higher priority. When A blocked again, B logged `LED ON` at 53,361 ms. That was a 2,245 ms gap between changes. B then went back to switching about every 500 ms.

## Restored sketch

The no-delay test was temporary. The submitted sketch uses priorities 1, 1 and includes all three delays. After uploading it again, A printed at 70,513 and 71,513 ms. B switched at 70,772, 71,272 and 71,772 ms.

![Serial Monitor after the normal delays were restored](images/serial-monitor.png)

[Espressif FreeRTOS API](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/system/freertos_idf.html)
