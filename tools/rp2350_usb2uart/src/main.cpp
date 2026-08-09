#include <Arduino.h>

void setup() {
  Serial.begin(115200);
  
  // Start Hardware UART0 on GPIO0 (TX), GPIO1 (RX)
  Serial1.setTX(0);
  Serial1.setRX(1);
  Serial1.begin(115200);

  pinMode(LED_BUILTIN, OUTPUT);
}

void loop() {
  // 1. Route USB Data -> Hardware UART (TX)
  while (Serial.available()) {
    Serial1.write(Serial.read());
  }

  // 2. Route Hardware UART (RX) -> USB Data
  while (Serial1.available()) {
    Serial.write(Serial1.read());
  }

  // 3. Heartbeat LED (toggle every 500ms)
  static uint32_t last_led_time = 0;
  if (millis() - last_led_time > 500) {
    last_led_time = millis();
    digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN));
  }
}
