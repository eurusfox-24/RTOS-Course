# Lecture 5 Lab 1 – FreeRTOS Queue

## Purpose

This lab demonstrates how two FreeRTOS tasks exchange data on an ESP32-S3. The Sensor Task produces simulated temperature readings, and the Display Task prints the readings it receives.

## How it works

1. `xQueueCreate(5, sizeof(int))` creates a queue with room for five integers.
2. The Sensor Task starts at 20 °C. `xQueueSend()` copies the current integer to the back of the queue. The task then increments its local value and waits one second before sending again.
3. The Display Task calls `xQueueReceive()` to take the oldest value and prints it as `Temperature: 20 C`. The receive call blocks while the queue is empty. The send call waits for a slot if the queue fills.

[Espressif FreeRTOS queue API](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/system/freertos_idf.html)

## Serial Monitor

Open [rtos_queue_assignment.ino](rtos_queue_assignment/rtos_queue_assignment.ino) in Arduino IDE, select **ESP32S3 Dev Module** and the board's USB port, then upload. Use **115200 baud** in Serial Monitor. This run used an ESP32-S3-DevKitC-1 v1.1 on COM9 with native USB CDC, Arduino IDE 2.3.10, and Espressif ESP32 core 3.3.12. The captured sequence shows every integer from 20 to 37 in order.

![Arduino Serial Monitor showing consecutive temperatures from 20 C to 37 C at 115200 baud](images/serial-monitor.png)

## Reflection

The queue lets each task do its own job. The sensor can leave up to five readings for the display to print in order, and the display can sleep until there is something new to print.
