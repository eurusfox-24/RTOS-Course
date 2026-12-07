# Lecture 4 Lab 1 - Memory Detective

The [sketch](MemoryDetective/MemoryDetective.ino) checks free heap before creating either task and again after each `xTaskCreate()`. Both tasks print every two seconds. The tests used an ESP32-S3-DevKitC-1 v1.1, Arduino IDE 2.3.10, ESP32 core 3.3.12, and Serial Monitor at 115200 baud over native USB. Set `kTaskStackBytes` to 4096 for the first run and 8192 for the second.

## Run 1 · 4,096 bytes per task

| Reading | Free heap (bytes) | Drop (bytes) |
| --- | ---: | ---: |
| Before tasks | 348,780 | |
| After Task A | 344,052 | 4,728 |
| After Task B | 339,324 | 4,728 |

Total drop was **9,456 bytes**.

![Serial Monitor for 4,096-byte stacks](images/serial-monitor-4096.png)

## Run 2 · 8,192 bytes per task

| Reading | Free heap (bytes) | Drop (bytes) |
| --- | ---: | ---: |
| Before tasks | 348,780 | |
| After Task A | 339,700 | 9,080 |
| After Task B | 330,876 | 8,824 |

Total drop was **17,904 bytes**.

![Serial Monitor for 8,192-byte stacks](images/serial-monitor-8192.png)

## Answers

1. **Did the free heap change?** Yes. Both runs started at 348,780 bytes, and the larger stacks left less free heap after each task was created.
2. **How much did it change?** After Task B, the larger-stack run had 8,448 bytes less free heap. The two larger stacks account for 8,192 requested bytes. The test measured total free heap, so the remaining 256 bytes are unexplained.
3. **Why does a task need a stack?** It keeps its function calls, local variables, and saved CPU state there so it can continue after a task switch.
4. **Why does task creation use RAM?** `xTaskCreate()` allocates the stack and a task control block. That block stores scheduler data like the priority and stack pointer. Both allocations stay in RAM while the task exists, even during a delay.

[Espressif FreeRTOS API](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/system/freertos_idf.html)
