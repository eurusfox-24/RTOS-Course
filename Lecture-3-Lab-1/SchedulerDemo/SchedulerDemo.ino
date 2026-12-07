#include <Arduino.h>
#include <esp_timer.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

constexpr BaseType_t kCore = 1;
constexpr UBaseType_t kTaskAPriority = 1;
constexpr UBaseType_t kTaskBPriority = 2;
constexpr int64_t kCharacterIntervalUs = 25000;

TaskHandle_t taskBHandle = nullptr;

void printSlowly(const char* text) {
  for (; *text != '\0'; ++text) {
    Serial.write(static_cast<uint8_t>(*text));
    const int64_t nextCharacterAt = esp_timer_get_time() + kCharacterIntervalUs;
    while (esp_timer_get_time() < nextCharacterAt) {
      // Simulate work between characters without giving up the core.
    }
  }
}

void taskA(void*) {
  for (unsigned round = 1; ; ++round) {
    Serial.printf("\nRound %u | core %d | priorities A=%u B=%u\n",
                  round, xPortGetCoreID(), kTaskAPriority, kTaskBPriority);
    printSlowly("Task A is printing ");

    const bool bIsBlocked = eTaskGetState(taskBHandle) == eBlocked;
    Serial.printf("\nTask B state before notification: %s\n",
                  bIsBlocked ? "Blocked" : "Unexpected state");
    Serial.printf("[%lld us] A calls xTaskNotifyGive\n", esp_timer_get_time());
    xTaskNotifyGive(taskBHandle);
    const int64_t returnedAt = esp_timer_get_time();
    Serial.printf("[%lld us] A returns from xTaskNotifyGive\n", returnedAt);

    printSlowly("Task A continues: slowly...");
    Serial.println("\nTask A finished the message.");
    vTaskDelay(pdMS_TO_TICKS(2500));  // Space out complete rounds.
  }
}

void taskB(void*) {
  for (;;) {
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    const int64_t runningAt = esp_timer_get_time();
    Serial.printf("\n[%lld us] Task B is running!\n", runningAt);
  }
}

void setup() {
  Serial.begin(115200);
  if (xTaskCreatePinnedToCore(taskB, "Task B", 4096, nullptr, kTaskBPriority,
                              &taskBHandle, kCore) != pdPASS) {
    Serial.println("Could not create Task B.");
    return;
  }
  if (xTaskCreatePinnedToCore(taskA, "Task A", 4096, nullptr, kTaskAPriority,
                              nullptr, kCore) != pdPASS) {
    Serial.println("Could not create Task A.");
  }
}

void loop() {
  vTaskSuspend(nullptr);  // The two lab tasks handle the demonstration.
}
