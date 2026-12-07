# Lecture 2 Lab 1

## Hardware and software

ESP32-S3-DevKitC-1 v1.1 with the onboard addressable RGB LED on GPIO 38. Tests used Arduino IDE 2.3.10, Espressif Arduino core 3.3.12, and Serial Monitor at 115200 baud over native USB. The red channel is set to 50 during the on phase.

## Baseline implementation

Task A prints `Task A alive` and delays for 1,000 ms. Task B turns the red LED on for 500 ms and off for 500 ms. Each task records timestamps from `millis()`. Both tasks are pinned to core 1, so they compete for the same core when they are Ready together.

![Arduino Serial Monitor at 115200 baud with Task A heartbeats and Task B LED transitions after restoring equal priorities](images/serial-monitor.png)

## Predictions and observations

The predictions below were recorded before changing the task priorities and running the experiments. Priority pairs are written in Task A, Task B order.

| Scenario | Prediction before testing | Actual observation | Did it match? Why? |
| --- | --- | --- | --- |
| A. Priorities 1, 1 | Both tasks will continue. Task A should print about once a second and Task B should change the LED state about every 500 ms. Equal priority gives neither task a guaranteed first turn. | Task A printed at 25,213, 26,213 and 27,213 ms. Task B logged off at 25,315 ms, on at 25,815 ms and off at 26,315 ms. | Yes. Both tasks ran. The sampled heartbeat interval was 1,000 ms and the sampled LED interval was 500 ms. |
| B. Priorities 2, 1 | Task A can run first when both are Ready. Its 1,000 ms delay should still let Task B run and keep the same blink period. | Task A printed at 10,813 and 11,813 ms. Task B logged on at 11,194 ms, off at 11,694 ms and on at 12,194 ms. | Yes. The 1,000 ms and 500 ms intervals matched the baseline while Task A had higher priority. |
| C. Priorities 1, 2 | Task B can run first when both are Ready. Its 500 ms delays should still let Task A print about once a second. | Task A printed at 1,514, 2,514 and 3,514 ms. Task B logged on at 1,514 ms, off at 2,014 ms and on at 2,514 ms. | Yes. The intervals again matched the baseline. Some LED events and heartbeats shared a timestamp at the monitor's millisecond resolution. |

Starvation prediction. With Task A at priority 2 and no block on core 1, Task B at priority 1 can miss LED transitions while Task A stays Ready or Running. Task B should resume once Task A blocks again.

## Priority experiments

Only the `xTaskCreatePinnedToCore()` priority arguments changed in the three normal runs. Both delays and the core assignment stayed the same. In the sampled segments, Task A logged every 1,000 ms and Task B changed state every 500 ms, giving a 1,000 ms full blink cycle in each configuration. The timestamps measure firmware activity as reported over serial.

## Temporary starvation experiment

After the three normal tests, a separate test sketch ran Task A at priority 2 and Task B at priority 1 on core 1. Sending `s` triggered one 1,800 ms interval where Task A kept looping without a delay. A clock check limited how often it printed so the trace stayed readable. Task B logged `LED OFF` at 51,116 ms. The no-delay window ran from 51,561 to 53,361 ms with Task A messages and zero Task B transitions. Task B next logged `LED ON` at 53,361 ms, 2,245 ms after its previous transition. It then returned to roughly 500 ms between transitions.

## Ready, Running and Blocked

Task A was Running when it printed its heartbeat, and Task B was Running when it changed the LED. Each call to `vTaskDelay()` moved the calling task to Blocked until its delay expired. It then moved to Ready and could run when the scheduler selected it. Both tasks were pinned to core 1, so the scheduler could prefer the higher-priority task when both were Ready on that core. While either task was Blocked, the other could run regardless of which one had higher priority.

In the normal runs, the sampled intervals remained 1,000 ms for Task A and 500 ms for Task B across all three settings. Changing priority affected which task could run first when they were Ready together. The wait in each task still determined when it became Ready again.

During the no-delay window, Task A at priority 2 continued printing between 51,561 and 53,361 ms. Task B had last turned the LED off at 51,116 ms. Its delay expired during the window, making it Ready. The scheduler continued selecting Task A because it stayed runnable at the higher priority. At 53,361 ms Task A reached its delay and Task B logged `LED ON` immediately afterward. The 2,245 ms gap between Task B transitions marks the temporary starvation.

## Final restored configuration

The starvation trial was temporary. The [submitted sketch](Lecture-2-Lab-1.ino) uses priorities 1 and 1 on core 1, with the 1,000 ms delay for Task A and both 500 ms delays for Task B restored. After recompiling and uploading it, the monitor showed Task A at 70,513 and 71,513 ms and Task B at 70,772, 71,272 and 71,772 ms. Both tasks had returned to their baseline periods.

[Espressif FreeRTOS scheduler and task API reference](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/system/freertos_idf.html)
