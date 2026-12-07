#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <iterator>

// ESP32-S3-DevKitC-1 v1.1 uses GPIO 38 for its addressable RGB LED.
constexpr uint8_t kLedPin = 38;
constexpr BaseType_t kLabCore = 1;
constexpr UBaseType_t kLedPriority = 1;
constexpr UBaseType_t kTimingPriority = 2;

struct Step {
  const char* color;
  uint8_t red;
  uint8_t green;
  uint8_t blue;
  uint16_t holdMs;
};

struct Pattern {
  char command;
  const char* name;
  const Step* steps;
  size_t count;
};

constexpr Step kRedBlink[] = {{"red", 50, 0, 0, 1000}, {"off", 0, 0, 0, 1000}};
constexpr Step kGreenBlink[] = {{"green", 0, 50, 0, 1000}, {"off", 0, 0, 0, 1000}};
constexpr Step kBlueBlink[] = {{"blue", 0, 0, 50, 1000}, {"off", 0, 0, 0, 1000}};
constexpr Step kWhiteBlink[] = {{"white", 50, 50, 50, 1000}, {"off", 0, 0, 0, 1000}};
constexpr Step kFastBlink[] = {{"red", 50, 0, 0, 250}, {"off", 0, 0, 0, 250}};
constexpr Step kRgbCycle[] = {
  {"red", 50, 0, 0, 500},
  {"green", 0, 50, 0, 500},
  {"blue", 0, 0, 50, 500},
  {"off", 0, 0, 0, 500},
};
constexpr Step kPersonalPattern[] = {
  {"teal", 0, 45, 50, 350},
  {"violet", 55, 0, 65, 600},
  {"amber", 70, 30, 0, 250},
  {"off", 0, 0, 0, 400},
};

constexpr Pattern kPatterns[] = {
  {'p', "D - Personal pattern", kPersonalPattern, std::size(kPersonalPattern)},
  {'r', "Baseline - Red blink", kRedBlink, std::size(kRedBlink)},
  {'g', "A - Green blink", kGreenBlink, std::size(kGreenBlink)},
  {'b', "A - Blue blink", kBlueBlink, std::size(kBlueBlink)},
  {'w', "A - White blink", kWhiteBlink, std::size(kWhiteBlink)},
  {'f', "B - Fast red blink", kFastBlink, std::size(kFastBlink)},
  {'c', "C - RGB cycle", kRgbCycle, std::size(kRgbCycle)},
};

TaskHandle_t ledTaskHandle = nullptr;
TaskHandle_t timingTaskHandle = nullptr;

void printCommands() {
  Serial.println("r: red | g: green | b: blue | w: white | f: fast | c: cycle | p: personal");
  Serial.println("t: vTaskDelay | u: vTaskDelayUntil | ?: commands");
}

void busyFor(unsigned long durationMs) {
  const unsigned long startedAt = millis();
  while (millis() - startedAt < durationMs) {
    // Keep this task runnable so a higher-priority task can preempt it.
  }
}

void timingTask(void*) {
  const TickType_t period = pdMS_TO_TICKS(300);

  for (;;) {
    uint32_t command = 0;
    xTaskNotifyWait(0, 0, &command, portMAX_DELAY);

    // Let the lower-priority LED task start its CPU work before the first release.
    vTaskDelay(pdMS_TO_TICKS(50));
    TickType_t lastWakeTick = xTaskGetTickCount();
    unsigned long previousStart = 0;
    for (unsigned sample = 1; sample <= 6; ++sample) {
      const unsigned long startedAt = millis();
      if (sample == 1) {
        Serial.printf("[%lu ms] HIGH start 1\n", startedAt);
      } else {
        Serial.printf("[%lu ms] HIGH start %u, interval %lu ms\n",
                      startedAt, sample, startedAt - previousStart);
      }
      previousStart = startedAt;
      busyFor(40);

      if (sample == 6) {
        break;
      }
      if (command == 't') {
        vTaskDelay(period);
      } else {
        vTaskDelayUntil(&lastWakeTick, period);
      }
    }

    xTaskNotifyGive(ledTaskHandle);
  }
}

void ledTask(void*) {
  const Pattern* selected = &kPatterns[0];
  size_t stepIndex = 0;
  Serial.println(selected->name);

  for (;;) {
    const int command = Serial.read();
    if (command == 't' || command == 'u') {
      Serial.println(command == 't' ? "Testing vTaskDelay" : "Testing vTaskDelayUntil");
      Serial.printf("[%lu ms] LOW work starts\n", millis());
      xTaskNotify(timingTaskHandle, static_cast<uint32_t>(command), eSetValueWithOverwrite);
      busyFor(120);
      Serial.printf("[%lu ms] LOW work ends\n", millis());
      ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
      Serial.println("Timing test complete. Resuming LED pattern.");
    } else if (command == '?') {
      printCommands();
    } else if (command >= 0) {
      for (const Pattern& pattern : kPatterns) {
        if (pattern.command == command) {
          selected = &pattern;
          stepIndex = 0;
          Serial.println(selected->name);
          break;
        }
      }
    }

    const Step& step = selected->steps[stepIndex];
    neopixelWrite(kLedPin, step.red, step.green, step.blue);
    Serial.printf("[%lu ms] LED %-6s RGB(%u, %u, %u), hold %u ms\n",
                  millis(), step.color, static_cast<unsigned>(step.red),
                  static_cast<unsigned>(step.green), static_cast<unsigned>(step.blue),
                  static_cast<unsigned>(step.holdMs));
    stepIndex = (stepIndex + 1) % selected->count;
    vTaskDelay(pdMS_TO_TICKS(step.holdMs));
  }
}

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("ESP32-S3 RGB and FreeRTOS lab. GPIO 38.");
  printCommands();

  // Both lab tasks share one core so their priorities govern who runs first.
  if (xTaskCreatePinnedToCore(timingTask, "Timing", 4096, nullptr, kTimingPriority,
                              &timingTaskHandle, kLabCore) != pdPASS) {
    Serial.println("Could not create the timing task.");
    return;
  }
  if (xTaskCreatePinnedToCore(ledTask, "RGB LED", 4096, nullptr, kLedPriority,
                              &ledTaskHandle, kLabCore) != pdPASS) {
    vTaskDelete(timingTaskHandle);
    Serial.println("Could not create the RGB LED task.");
  }
}

void loop() {
  vTaskDelay(pdMS_TO_TICKS(1000));
}
