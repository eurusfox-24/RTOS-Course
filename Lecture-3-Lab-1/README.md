# Lecture 3 Lab 1

## Purpose and setup

This lab checks what happens when one FreeRTOS task wakes another on the same core. The [sketch](SchedulerDemo/SchedulerDemo.ino) ran on an ESP32-S3-DevKitC-1 v1.1 with Arduino IDE 2.3.10, ESP32 core 3.3.12, and Serial Monitor at 115200 baud.

Both tasks run on core 1. Task A prints one character every 25 ms using the ESP timer. Partway through, it calls `xTaskNotifyGive()`. Task B waits in `ulTaskNotifyTake()` and prints when it wakes. Task A delays between rounds. Only `kTaskBPriority` changes between tests. Task A stays at priority 1.

## Predictions and results

| A, B priorities | Prediction before testing | What the trace showed | Match? |
| --- | --- | --- | --- |
| 1, 2 | B runs before A returns from the notification. A then finishes its message. | A called at 31,897,222 us, B ran at 31,897,252 us, and A returned at 31,897,296 us. | Yes. B preempted A. |
| 1, 1 | A likely returns first. A scheduler tick can let B run during the message. | A returned at 6,140,240 us. B ran at 6,140,903 us between the `T` and `ask A continues` fragments. | Yes. A went on printing before B got a turn. |
| 1, 3 | B preempts A in the same order as with priority 2. | A called at 13,127,222 us, B ran at 13,127,253 us, and A returned at 13,127,282 us. | Yes. B had higher priority in both runs. |

![Serial Monitor for Task A at priority 1 and Task B at priority 2](images/serial-monitor.png)

## Scheduler behaviour

A task is Running while it is using the CPU. Task A was Running while it printed its message. A Ready task can run when the scheduler gives it a turn. A Blocked task is waiting for something before it can run again. At the start of each round, Task B was Blocked inside `ulTaskNotifyTake()` because there was no notification to read.

When Task A called `xTaskNotifyGive()`, it increased Task B's notification count. That moved B to Ready. In the 1, 2 test, B printed at 31,897,252 us, before A returned from the call. B had the higher priority, so the scheduler gave it the core while A's message was still in progress. The test with B at priority 3 showed the same order.

At equal priority, A returned first and printed the `T` in its next line. B printed 663 us after A returned. That fits a scheduler tick giving another Ready task of the same priority a turn.

After printing, B reached `ulTaskNotifyTake()` again and went back to Blocked. When A got the core back, FreeRTOS restored its saved execution context. The rest of the line, `ask A continues`, showed that A resumed from where it had stopped.

[Espressif FreeRTOS API](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/system/freertos_idf.html)
