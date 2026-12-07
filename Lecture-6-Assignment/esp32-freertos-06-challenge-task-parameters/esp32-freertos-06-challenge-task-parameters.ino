/**
 * FreeRTOS Mutex Challenge
 *
 * Pass a parameter to a task using a mutex.
 *
 * Original by Shawn Hymel, January 20, 2021.
 * License: 0BSD
 * Adapted from the Moodle starter for the ESP32-S3-DevKitC-1 v1.1.
 */

#include <Arduino.h>
#include <cerrno>
#include <climits>
#include <cstdlib>
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"

#if CONFIG_FREERTOS_UNICORE
constexpr BaseType_t kAppCore = 0;
#else
constexpr BaseType_t kAppCore = 1;
#endif

constexpr int kLedPin = 38;
constexpr uint8_t kRedBrightness = 24;
SemaphoreHandle_t parameterMutex = nullptr;
bool parameterCopied = false;  // Accessed only while holding parameterMutex.

void blinkLED(void* parameters) {
  xSemaphoreTake(parameterMutex, portMAX_DELAY);
  const int blinkDelayMs = *static_cast<const int*>(parameters);
  Serial.printf("blinkLED copied: %d ms\n", blinkDelayMs);
  parameterCopied = true;
  xSemaphoreGive(parameterMutex);

  // Use the task's own copy and round up to a whole scheduler tick.
  const auto blinkTicks = static_cast<TickType_t>(
      (static_cast<uint64_t>(blinkDelayMs) * configTICK_RATE_HZ + 999) / 1000);
  bool ledOn = false;
  unsigned loggedTransitions = 0;

  for (;;) {
    ledOn = !ledOn;
    rgbLedWrite(kLedPin, ledOn ? kRedBrightness : 0, 0, 0);
    if (loggedTransitions < 4) {
      Serial.printf("[%lu ms] GPIO %d %s\n", millis(), kLedPin, ledOn ? "ON" : "OFF");
      ++loggedTransitions;
    }
    vTaskDelay(blinkTicks);
  }
}

int readBlinkDelay() {
  for (;;) {
    while (Serial.available() == 0) {
      vTaskDelay(pdMS_TO_TICKS(20));
    }
    String input = Serial.readStringUntil('\n');
    input.trim();
    if (input.isEmpty()) {
      continue;
    }

    char* end = nullptr;
    errno = 0;
    const long value = strtol(input.c_str(), &end, 10);
    if (errno == 0 && *end == '\0' && value > 0 && value <= INT_MAX) {
      return static_cast<int>(value);
    }
    Serial.println("Enter a positive whole number of milliseconds.");
  }
}

void setup() {
  Serial.begin(115200);
  vTaskDelay(pdMS_TO_TICKS(1000));
  Serial.println("\n--- FreeRTOS Mutex Challenge ---");
  Serial.println("Enter the delay in milliseconds.");

  int delayArg = readBlinkDelay();
  parameterMutex = xSemaphoreCreateMutex();
  if (parameterMutex == nullptr) {
    Serial.println("Could not create the parameter mutex.");
    return;
  }

  Serial.printf("setup() sending local int: %d ms\n", delayArg);
  Serial.println("setup() waiting for blinkLED to copy it.");
  if (xTaskCreatePinnedToCore(blinkLED, "Blink LED", 4096, &delayArg,
                              1, nullptr, kAppCore) != pdPASS) {
    vSemaphoreDelete(parameterMutex);
    parameterMutex = nullptr;
    Serial.println("Could not create Blink LED task.");
    return;
  }

  for (;;) {
    xSemaphoreTake(parameterMutex, portMAX_DELAY);
    const bool copied = parameterCopied;
    xSemaphoreGive(parameterMutex);
    if (copied) {
      break;
    }
    vTaskDelay(1);
  }
  Serial.println("setup() done after confirming the copy.");
}

void loop() {
  vTaskDelay(pdMS_TO_TICKS(1000));
}
