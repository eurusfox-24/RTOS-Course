#include <Arduino.h>
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"

constexpr UBaseType_t kQueueLength = 5;
constexpr uint32_t kTaskStackBytes = 4096;

QueueHandle_t temperatureQueue = nullptr;

void sensorTask(void*) {
  int temperature = 20;

  for (;;) {
    // Wait for space if the queue fills, so readings stay in order.
    if (xQueueSend(temperatureQueue, &temperature, portMAX_DELAY) == pdPASS) {
      ++temperature;
    }
    vTaskDelay(pdMS_TO_TICKS(1000));
  }
}

void displayTask(void*) {
  int receivedTemperature;

  for (;;) {
    // The queue blocks this task until a reading is available.
    if (xQueueReceive(temperatureQueue, &receivedTemperature, portMAX_DELAY) == pdPASS) {
      Serial.printf("Temperature: %d C\n", receivedTemperature);
    }
  }
}

void setup() {
  Serial.begin(115200);

  // Give the native USB monitor time to connect so it can show the first reading.
  const unsigned long serialStarted = millis();
  while (!Serial && millis() - serialStarted < 10000) {
    delay(10);
  }
  delay(1000);

  temperatureQueue = xQueueCreate(kQueueLength, sizeof(int));
  if (temperatureQueue == nullptr) {
    Serial.println("Could not create temperature queue.");
    return;
  }

  TaskHandle_t displayHandle = nullptr;
  if (xTaskCreate(displayTask, "Display", kTaskStackBytes, nullptr, 1, &displayHandle) != pdPASS) {
    vQueueDelete(temperatureQueue);
    Serial.println("Could not create Display Task.");
    return;
  }

  if (xTaskCreate(sensorTask, "Sensor", kTaskStackBytes, nullptr, 1, nullptr) != pdPASS) {
    vTaskDelete(displayHandle);
    vQueueDelete(temperatureQueue);
    Serial.println("Could not create Sensor Task.");
  }
}

void loop() {
  vTaskSuspend(nullptr);
}
