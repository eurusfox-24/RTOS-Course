# Lecture 3 Lab 1

## Purpose

Investigate how FreeRTOS schedules two tasks pinned to the same core when one task wakes the other with a notification. Compare higher-priority preemption with equal-priority scheduling.

## Hardware and software

- ESP32-S3-DevKitC-1 v1.1 connected over USB
- Arduino IDE 2.3.10 and ESP32 by Espressif Systems 3.3.12
- Serial Monitor at 115200 baud

## Test setup

Open [SchedulerDemo.ino](SchedulerDemo/SchedulerDemo.ino) in Arduino IDE, select **ESP32S3 Dev Module** and the board’s USB port, then upload. Enable **USB CDC On Boot** when using the board’s native USB port. Open Serial Monitor at **115200 baud**. Task A and Task B are pinned to core 1. Task A writes its message character by character and calls `xTaskNotifyGive()` partway through. Task B waits in `ulTaskNotifyTake()` and prints when it runs.

Task A stays runnable throughout the timed character output. The 25 ms spacing uses the ESP timer. A FreeRTOS delay spaces out completed rounds after Task A prints its final line. For each experiment, set `kTaskBPriority` to the value in the table and upload the sketch again. Task A stays at priority 1 and both notification calls stay the same.

## Predictions and observations

The predictions were recorded before changing priorities or running the scenarios.

| Scenario | Prediction before testing | Actual observation | Match and explanation |
| --- | --- | --- | --- |
| A. Task A = 1, Task B = 2 | Task B should interrupt Task A when it receives the notification. B should print before A finishes the notification call, and A should then finish its message. | In the captured round 4, A logged the call at 31,897,222 µs, B ran at 31,897,252 µs, and A returned at 31,897,296 µs. A then finished its message. | Matched. The scheduler ran B as soon as it became Ready at the higher priority. |
| B. Task A = 1, Task B = 1 | Task B becomes Ready. Task A will likely return from the notification call first, and a scheduler tick can let Task B run while A is still printing. | In round 2, A returned at 6,140,240 µs and began printing the continuation. B ran at 6,140,903 µs, between the `T` and `ask A continues` fragments. | Matched. A kept running after the call. The later switch while it was still printing was consistent with equal-priority time slicing. |
| C. Task A = 1, Task B = 3 | Task B should interrupt Task A as in Scenario A. A priority of 3 should give the same order within this two-task comparison. | In round 3, A logged the call at 13,127,222 µs, B ran at 13,127,253 µs, and A returned at 13,127,282 µs. | Matched. B was again the higher-priority task, so the order matched Scenario A. |

## Serial Monitor evidence

The screenshot shows Scenario A at 115200 baud. Task B reports that it is running between Task A's call and return markers, then Task A finishes its message.

![Real Arduino Serial Monitor trace for priorities A=1 and B=2](images/serial-monitor.png)

## Scheduler behaviour

A task is **Running** when it is executing on a CPU core. In the trace, Task A was Running while it printed its message. A **Ready** task can execute as soon as the scheduler selects it. A **Blocked** task waits for an event before it becomes eligible to run. The state check reported Task B as Blocked before each sampled notification because it was waiting in `ulTaskNotifyTake()` with no pending notification.

When Task A called `xTaskNotifyGive()`, FreeRTOS incremented Task B’s notification count and moved it to Ready. Both tasks ran on core 1, so only one could execute there at a time. In the Scenario A screenshot, Task B ran at 31,897,252 µs and Task A recorded its return from the call at 31,897,296 µs. The order shows that B preempted A while A’s message was still in progress. Scenario C showed the same order because B again had the higher priority.

With equal priorities, Task A returned first and printed the `T` of its continuation before Task B ran. B's line appeared 663 µs after the return marker, while the message was still in progress. This is consistent with the scheduler sharing the core between Ready tasks of equal priority on a tick.

After printing, B reached `ulTaskNotifyTake()` again and went back to Blocked. FreeRTOS restores Task A’s saved execution context when it schedules A, including its position in the character loop. The equal-priority trace showed this directly when `ask A continues` followed B’s message.

[Espressif FreeRTOS scheduler and task API reference](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/system/freertos_idf.html)
