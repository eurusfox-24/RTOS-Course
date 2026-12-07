# Lecture 3 Lab 2

## Hardware and software

The sketch compiled and uploaded to an ESP32-S3-DevKitC-1 v1.1 with the onboard RGB LED on GPIO 38. The test used Arduino IDE 2.3.10, Espressif ESP32 core 3.3.12, ESP32S3 Dev Module on COM9, and Serial Monitor at 115200 baud with New Line selected.

## Task design and handles

| Task | Core | Priority | Work |
| --- | --- | --- | --- |
| Serial | 1 | 2 | Reads commands, updates the shared blink interval, and controls the LED task. |
| RGB LED | 1 | 1 | Toggles the RGB LED and waits for the selected interval after each change. |

Both handles are stored by passing their addresses to `xTaskCreatePinnedToCore()`. The Serial task uses `ledTaskHandle` with `vTaskSuspend()` and `vTaskResume()`. The default interval is 500 ms for each ON and OFF phase. The Serial task accepts only 250, 500, and 1000 ms as interval values. The shared interval is atomic. A mutex lets the Serial task suspend the LED task between LED writes.

## Predictions and observations

| Situation | Prediction before testing | Actual observation | Match? |
| --- | --- | --- | --- |
| Normal | The LED keeps blinking while the Serial task waits for input. A valid interval changes the blink speed, and invalid input leaves it at the last accepted value. | At 500 ms, the edge count rose by two per second with no commands sent. Serial accepted 500 and 1000, then rejected 123. At 1000 ms, the trace alternated ON and OFF each second. | Yes. LED activity continued during idle Serial input, and only valid values changed the interval. |
| Suspended | The LED stops changing and holds its current state. The Serial task can still accept a new interval. | The board reported `Suspended` at edge 107 with the output held ON. Serial accepted 250 ms and answered a second `suspend` command while the LED task was still suspended. | Yes. Only the LED task stopped executing. |
| Resumed | The LED starts toggling again and uses the latest accepted interval, including one entered while suspended. | The board reported `Ready` and selected 250 ms. Subsequent samples at 110014 and 111014 ms showed edges 110 and 114. | Yes. The edge count advanced four times in one second, consistent with the new 250 ms interval. |

## Suspend and resume test

The Serial Monitor traces show the commanded LED state and the cumulative number of transitions. Each activity report samples the LED once a second, so consecutive samples can show the same ON or OFF state when an even number of transitions occurred between them.

### Running

![Serial Monitor showing alternating ON and OFF states at 1000 ms](images/running.png)

### Suspended

![Serial Monitor showing edge 107 held ON and a 250 ms command accepted during suspension](images/suspended.png)

### Resumed

![Serial Monitor showing the LED task Ready and the edge count advancing at 250 ms](images/resumed.png)

## Task states

| Situation | Serial task | RGB LED task |
| --- | --- | --- |
| Normal | Running when it checks or handles input. Blocked during its 20 ms delay, then Ready when the delay expires. | Running during an LED write. Blocked during the blink delay, then Ready until scheduled again. |
| Suspended | Running when it handles `suspend` or later commands, and Blocked during its normal delay. | Suspended after `vTaskSuspend()`. The previous ON or OFF value stays on the output until the task can write again. |
| Resumed | Running when it calls `vTaskResume()` and reports the result. It usually then enters its normal delay. | Ready immediately after resume in the trace. It becomes Running when the scheduler selects it, then Blocked again during the blink delay. |

## Reflection

A task function contains the instructions for a task. FreeRTOS creates a task instance from that function, and the handle identifies that particular instance. In this sketch the Serial task uses the LED handle to control just the RGB LED task. Both tasks are pinned to core 1, so only one of them executes on that core at a time.

In the normal test the LED edge count kept increasing while the Serial task waited for input. The LED task spends most of its time Blocked in its timed delay and runs briefly to change the output. After `suspend`, the trace reported edge 107 with the LED held ON. The LED task entered the Suspended state, so the scheduler skipped it even after enough time had passed for another blink. The Serial task could still accept 250 ms because it has its own execution and updates the shared interval.

Sending `resume` moved the LED task to Ready. The higher-priority Serial task printed that state before the LED task ran again. The next two samples advanced from edge 110 to 114 in a second, showing the updated blink rate.

[Espressif FreeRTOS task API](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/system/freertos_idf.html)
