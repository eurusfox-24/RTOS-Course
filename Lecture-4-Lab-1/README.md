# Lecture 4 Lab 1 – Memory Detective

## Setup

Both runs used an ESP32-S3-DevKitC-1 v1.1 over native USB on COM9, Arduino IDE 2.3.10, and ESP32 by Espressif Systems 3.3.12. In the [sketch](MemoryDetective/MemoryDetective.ino), Task A and Task B each print a message every two seconds. The sketch calls `xPortGetFreeHeapSize()` before creating either task and after creating each one.

To reproduce the runs, select **ESP32S3 Dev Module**, open Serial Monitor at **115200 baud**, and upload with `kTaskStackBytes` set to 4096. Then set it to 8192 and upload again. The same constant supplies the stack size to both tasks. Both tasks were created successfully in both hardware runs.

## Run 1 · 4,096 bytes per task

| Measurement point | Free heap (bytes) | Drop since previous reading (bytes) |
| --- | ---: | ---: |
| Before creating tasks | 348,780 | |
| After Task A | 344,052 | 4,728 |
| After Task B | 339,324 | 4,728 |

Total heap decrease: **9,456 bytes**.

![Arduino Serial Monitor showing the three measurements for 4,096-byte stacks](images/serial-monitor-4096.png)

## Run 2 · 8,192 bytes per task

| Measurement point | Free heap (bytes) | Drop since previous reading (bytes) |
| --- | ---: | ---: |
| Before creating tasks | 348,780 | |
| After Task A | 339,700 | 9,080 |
| After Task B | 330,876 | 8,824 |

Total heap decrease: **17,904 bytes**.

![Arduino Serial Monitor showing the three measurements for 8,192-byte stacks](images/serial-monitor-8192.png)

## Answers

**a. Did the free heap change?** Yes. Both runs started with 348,780 bytes free. The run with larger stacks had less heap left after creating each task.

**b. What happened to the free heap?** After both tasks were created, the larger-stack run had **8,448 bytes less free heap** (339,324 − 330,876). Doubling both stacks adds 8,192 bytes of requested stack space. The measured decrease was 256 bytes larger than that. The free-heap readings measure overall memory use, so this test leaves the source of the extra 256 bytes undetermined.

**c. Why does a task need stack memory?** Each task needs its own space for function calls, local variables, and saved CPU state. FreeRTOS can then switch away from that task and let it continue later from where it stopped.

**d. Why does creating a FreeRTOS task use RAM?** With `xTaskCreate()`, FreeRTOS allocates the stack and a task control block from the heap. The control block stores information the scheduler uses, including the task's priority and stack pointer. Those allocations stay in RAM while the task exists, including during `vTaskDelay()`.

[Espressif FreeRTOS task creation reference](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/system/freertos_idf.html)
