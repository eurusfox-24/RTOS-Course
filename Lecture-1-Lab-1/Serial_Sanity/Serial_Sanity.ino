void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("Hello from ESP32-S3");
}

void loop() {
  static unsigned long tick = 0;
  Serial.printf("tick %lu\n", tick++);
  delay(500);
}
