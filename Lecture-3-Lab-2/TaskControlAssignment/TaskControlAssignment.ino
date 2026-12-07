#include <Arduino.h>
#include <atomic>
#include <cstring>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <freertos/task.h>

constexpr BaseType_t kCore = 1;
constexpr UBaseType_t kSerialPriority = 2;
constexpr UBaseType_t kLedPriority = 1;
constexpr uint8_t kRgbPin = 38;
constexpr uint8_t kBrightness = 50;

TaskHandle_t serialTaskHandle = nullptr;
TaskHandle_t ledTaskHandle = nullptr;
SemaphoreHandle_t ledMutex = nullptr;
std::atomic<uint32_t> blinkIntervalMs{500};

// The mutex protects the LED write and its recorded transition.
uint32_t ledTransitions = 0;
uint32_t appliedIntervalMs = 500;
bool ledIsOn = false;
bool ledSuspended = false;  // Used only by the Serial task.

void ledTask(void*) {
  for (;;) {
    xSemaphoreTake(ledMutex, portMAX_DELAY);
    ledIsOn = !ledIsOn;
    rgbLedWrite(kRgbPin, ledIsOn ? kBrightness : 0, 0, 0);
    ++ledTransitions;
    appliedIntervalMs = blinkIntervalMs.load();
    const uint32_t intervalMs = appliedIntervalMs;
    xSemaphoreGive(ledMutex);
    vTaskDelay(pdMS_TO_TICKS(intervalMs));
  }
}

void handleCommand(const char* command) {
  if (strcmp(command, "suspend") == 0) {
    if (ledSuspended) {
      Serial.println("LED task is already suspended.");
      return;
    }

    // Wait for any RGB write to finish before suspending its task.
    xSemaphoreTake(ledMutex, portMAX_DELAY);
    vTaskSuspend(ledTaskHandle);
    ledSuspended = true;
    const bool heldOn = ledIsOn;
    const uint32_t transitions = ledTransitions;
    xSemaphoreGive(ledMutex);
    const bool suspended = eTaskGetState(ledTaskHandle) == eSuspended;
    Serial.printf("suspend -> LED task %s | edge %lu | LED held %s\n",
                  suspended ? "Suspended" : "unexpected state",
                  static_cast<unsigned long>(transitions), heldOn ? "ON" : "OFF");
    return;
  }

  if (strcmp(command, "resume") == 0) {
    if (!ledSuspended) {
      Serial.println("LED task is already active.");
      return;
    }

    vTaskResume(ledTaskHandle);
    ledSuspended = false;
    const bool ready = eTaskGetState(ledTaskHandle) == eReady;
    Serial.printf("resume -> LED task %s | selected interval %lu ms\n",
                  ready ? "Ready" : "resumed",
                  static_cast<unsigned long>(blinkIntervalMs.load()));
    return;
  }

  uint32_t intervalMs = 0;
  if (strcmp(command, "250") == 0) {
    intervalMs = 250;
  } else if (strcmp(command, "500") == 0) {
    intervalMs = 500;
  } else if (strcmp(command, "1000") == 0) {
    intervalMs = 1000;
  } else {
    Serial.printf("Rejected '%s'. Use 250, 500, 1000, suspend, or resume.\n", command);
    return;
  }

  blinkIntervalMs.store(intervalMs);
  Serial.printf("Accepted %lu ms | LED task %s\n",
                static_cast<unsigned long>(intervalMs),
                ledSuspended ? "suspended" : "active");
}

void serialTask(void*) {
  char line[24];
  size_t length = 0;
  bool invalidLine = false;
  uint32_t lastReport = millis();
  uint32_t lastReportedTransition = 0;

  Serial.println("Commands: 250, 500, 1000, suspend, resume");
  for (;;) {
    for (size_t readCount = 0; readCount < sizeof(line) && Serial.available() > 0;
         ++readCount) {
      const int input = Serial.read();
      if (input < 0) {
        break;
      }
      if (input == '\n' || input == '\r') {
        if (invalidLine) {
          Serial.println("Rejected invalid command.");
        } else if (length > 0) {
          line[length] = '\0';
          handleCommand(line);
        }
        length = 0;
        invalidLine = false;
      } else if (input < 32 || input > 126 || length == sizeof(line) - 1) {
        invalidLine = true;
      } else if (!invalidLine) {
        line[length++] = static_cast<char>(input);
      }
    }

    const uint32_t now = millis();
    if (now - lastReport >= 1000) {
      lastReport = now;
      xSemaphoreTake(ledMutex, portMAX_DELAY);
      const uint32_t transitions = ledTransitions;
      const uint32_t intervalMs = appliedIntervalMs;
      const bool on = ledIsOn;
      xSemaphoreGive(ledMutex);

      if (!ledSuspended && transitions != lastReportedTransition) {
        lastReportedTransition = transitions;
        Serial.printf("[%lu ms] LED edge %lu | %s | interval %lu ms\n",
                      static_cast<unsigned long>(now),
                      static_cast<unsigned long>(transitions), on ? "ON" : "OFF",
                      static_cast<unsigned long>(intervalMs));
      }
    }
    vTaskDelay(pdMS_TO_TICKS(20));
  }
}

void setup() {
  Serial.begin(115200);
  ledMutex = xSemaphoreCreateMutex();
  if (ledMutex == nullptr ||
      xTaskCreatePinnedToCore(ledTask, "RGB LED", 4096, nullptr, kLedPriority,
                              &ledTaskHandle, kCore) != pdPASS ||
      xTaskCreatePinnedToCore(serialTask, "Serial", 4096, nullptr, kSerialPriority,
                              &serialTaskHandle, kCore) != pdPASS) {
    Serial.println("Could not start the lab tasks.");
  }
}

void loop() {
  vTaskSuspend(nullptr);
}
