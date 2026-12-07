#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

constexpr uint8_t kRgbPin = 38;
constexpr uint8_t kBrightness = 50;
constexpr BaseType_t kTaskCore = 1;

void taskA(void*) {
  for (;;) {
    Serial.printf("[%lu ms] Task A alive\n", millis());
    vTaskDelay(pdMS_TO_TICKS(1000));
  }
}

void taskB(void*) {
  for (;;) {
    rgbLedWrite(kRgbPin, kBrightness, 0, 0);
    Serial.printf("[%lu ms] Task B LED ON\n", millis());
    vTaskDelay(pdMS_TO_TICKS(500));

    rgbLedWrite(kRgbPin, 0, 0, 0);
    Serial.printf("[%lu ms] Task B LED OFF\n", millis());
    vTaskDelay(pdMS_TO_TICKS(500));
  }
}

void setup() {
  Serial.begin(115200);
  delay(500);

  if (xTaskCreatePinnedToCore(taskA, "Task A", 4096, nullptr, 1, nullptr, kTaskCore) != pdPASS) {
    Serial.println("Could not create Task A");
  }
  if (xTaskCreatePinnedToCore(taskB, "Task B", 4096, nullptr, 1, nullptr, kTaskCore) != pdPASS) {
    Serial.println("Could not create Task B");
  }
}

void loop() {
  vTaskDelay(pdMS_TO_TICKS(1000));
}
