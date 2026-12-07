#include <Arduino.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

constexpr uint32_t kTaskStackBytes = 4096;

TaskHandle_t taskAHandle = nullptr;
TaskHandle_t taskBHandle = nullptr;

void printFreeHeap(const char* label) {
  Serial.printf("%s: %u bytes\n", label,
                static_cast<unsigned>(xPortGetFreeHeapSize()));
}

void taskA(void*) {
  for (;;) {
    Serial.println("Task A is running");
    vTaskDelay(pdMS_TO_TICKS(2000));
  }
}

void taskB(void*) {
  for (;;) {
    Serial.println("Task B is running");
    vTaskDelay(pdMS_TO_TICKS(2000));
  }
}

void setup() {
  Serial.begin(115200);

  // Give the native USB Serial Monitor time to reconnect after upload.
  const unsigned long serialStarted = millis();
  while (!Serial && millis() - serialStarted < 15000) {
    delay(10);
  }
  delay(1000);

  Serial.println("\n=== RTOS Memory Demo ===");
  Serial.printf("Task stack size: %lu bytes per task\n",
                static_cast<unsigned long>(kTaskStackBytes));
  printFreeHeap("Free heap before tasks");

  Serial.println("\nCreating Task A...");
  const BaseType_t resultA = xTaskCreate(
      taskA, "TaskA", kTaskStackBytes, nullptr, 1, &taskAHandle);
  Serial.println(resultA == pdPASS ? "Task A created." : "Task A creation FAILED.");
  printFreeHeap("Free heap after Task A");

  delay(1000);

  Serial.println("\nCreating Task B...");
  const BaseType_t resultB = xTaskCreate(
      taskB, "TaskB", kTaskStackBytes, nullptr, 1, &taskBHandle);
  Serial.println(resultB == pdPASS ? "Task B created." : "Task B creation FAILED.");
  printFreeHeap("Free heap after Task B");

  Serial.println("\n=== Demo finished ===");
}

void loop() {
  delay(1000);
}
