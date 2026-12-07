# Lecture 6 Assignment - Mutex Challenge

The [sketch](esp32-freertos-06-challenge-task-parameters/esp32-freertos-06-challenge-task-parameters.ino) keeps the delay as a local `int` in `setup()`. The `blinkLED` task copies it under a mutex and drives the onboard RGB LED on GPIO 38.

## Hardware test

The tests used an ESP32-S3-DevKitC-1 v1.1, Arduino IDE 2.3.10, and ESP32 core 3.3.12. Upload as **ESP32S3 Dev Module**, open Serial Monitor at 115200 baud with New Line, and send `500`. Reset the board and send `200` for the second run. In both tests, `blinkLED copied` printed before `setup() done after confirming the copy`.

| Input | Value copied | First four GPIO 38 writes (ms from boot) | Time between writes |
| ---: | ---: | --- | ---: |
| 500 ms | 500 ms | 8196 ON, 8696 OFF, 9196 ON, 9696 OFF | 500 ms |
| 200 ms | 200 ms | 6576 ON, 6776 OFF, 6976 ON, 7176 OFF | 200 ms |

![Serial Monitor for the 500 ms and 200 ms tests](images/serial-monitor.png)

## Answers

1. **Why is the address unsafe?** The local variable's lifetime ends when `setup()` returns. The task could still have its address after the stack memory is reused.
2. **When does the task copy the value?** At the start of `blinkLED`, it takes the mutex, reads the pointer as a `const int*`, and copies the value to its own local `int`. It sets `parameterCopied` before releasing the mutex.
3. **How does `setup()` wait?** It checks `parameterCopied` under the same mutex. If the flag is false, it releases the mutex, waits one tick, and checks again. It returns after it sees that the copy is done.
4. **Why is this a demo hack?** The mutex protects the copy and the flag. The flag is what tells `setup()` to finish. A real application could use a queue to send a copy of the `int`, or a task notification if it needs an acknowledgement.

[Espressif FreeRTOS API](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/system/freertos_idf.html)
