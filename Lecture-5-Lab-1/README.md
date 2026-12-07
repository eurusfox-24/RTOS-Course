# Lecture 5 Lab 1 - FreeRTOS Queue

## Purpose

This lab shows how one FreeRTOS task can send data to another through a queue.

## How it works

The Sensor task starts at 20 C. It uses `xQueueSend()` to copy the current temperature into a five-integer queue, adds 1, then waits a second. The Display task uses `xQueueReceive()` to take the oldest value and print it. It waits when the queue is empty. The Sensor task waits for room if the queue fills.

## Serial Monitor

Upload the [sketch](rtos_queue_assignment/rtos_queue_assignment.ino) as **ESP32S3 Dev Module** and open Serial Monitor at 115200 baud. The ESP32-S3-DevKitC-1 v1.1 printed every integer from 20 to 37 in order. The run used native USB, Arduino IDE 2.3.10, and ESP32 core 3.3.12.

![Serial Monitor showing temperatures 20 C through 37 C](images/serial-monitor.png)

## Reflection

The queue keeps the readings in order while each task does its own job. The sensor can leave up to five readings in the queue, and the display can wait until there is something to print.

[Espressif FreeRTOS API](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/system/freertos_idf.html)
