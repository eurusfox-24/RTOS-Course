# Lecture 3 Lab 2

## Setup and task design

The [sketch](TaskControlAssignment/TaskControlAssignment.ino) ran on an ESP32-S3-DevKitC-1 v1.1 with the RGB LED on GPIO 38. The test used Arduino IDE 2.3.10, ESP32 core 3.3.12, and Serial Monitor at 115200 baud with New Line.

| Task | Core | Priority | Job |
| --- | --- | --- | --- |
| Serial | 1 | 2 | Reads commands, sets the blink interval, and controls the LED task. |
| RGB LED | 1 | 1 | Changes the LED state and waits for the selected interval. |

`xTaskCreatePinnedToCore()` stores the two handles. The Serial task passes `ledTaskHandle` to `vTaskSuspend()` and `vTaskResume()`. The interval is atomic. It starts at 500 ms for each ON and OFF phase and accepts 250, 500, or 1000 ms. A mutex lets the Serial task suspend the LED task between LED writes.

## Predictions and results

| Test | Prediction before testing | Observation | Match? |
| --- | --- | --- | --- |
| Normal | The LED keeps blinking without input. Only valid values change the speed. | At 500 ms the edge count rose twice a second. Serial accepted 500 and 1000 and rejected 123. At 1000 ms the LED state changed each second. | Yes. The LED ran while Serial waited. |
| Suspended | The LED holds its last state. Serial still accepts a new interval. | The LED held ON at edge 107. Serial accepted 250 and replied to a second `suspend` command. | Yes. Serial still worked. |
| Resumed | The LED starts toggling at the latest interval. | Serial reported Ready. At 110,014 and 111,014 ms the edge counts were 110 and 114. | Yes. Four changes in a second match 250 ms per change. |

## Serial Monitor

The trace reports the LED state and edge count once a second.

![Normal operation with the 1000 ms interval](images/running.png)

![LED held ON while Serial accepts 250 ms](images/suspended.png)

![LED task back to Ready and toggling at 250 ms](images/resumed.png)

## Task states

| Test | Serial task | RGB LED task |
| --- | --- | --- |
| Normal | Running when checking or handling input. Blocked during its 20 ms delay and Ready when that delay ends. | Running during writes and Blocked during the blink delay. Ready when the blink delay ends. |
| Suspended | Keeps handling commands and taking its usual delay. | Suspended after `vTaskSuspend()`. The output holds its last state. |
| Resumed | Running while it calls `vTaskResume()` and reports the result. | Ready after the call. It becomes Running when it gets CPU time, then Blocked again during the blink delay. |

## Reflection

The task function contains the code. A task instance is what FreeRTOS creates to run that code. Its handle is how the Serial task finds that specific instance when it needs to pause or resume it. Both tasks use the same core and take turns running.

At the start, the LED kept blinking even when there were no Serial commands. The LED task spent most of its time Blocked in its delay, then ran briefly to change the output. After `suspend`, the edge counter stayed at 107 and the LED held ON. The LED task was Suspended and needed a resume command to run again. The Serial task was still able to accept 250 ms and save it in the shared interval.

When Serial called `vTaskResume()`, the LED task became Ready. Serial printed the state first because it had higher priority. The edge count then went from 110 to 114 in a second, which matched the new 250 ms interval.

[Espressif FreeRTOS API](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/system/freertos_idf.html)
