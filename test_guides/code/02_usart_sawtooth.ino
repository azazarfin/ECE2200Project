// Test 2: Arduino Nano -> STM32 USART sawtooth transmitter.
// Wiring: Nano D1/TX -> STM32 PA10, and both boards share GND.

uint8_t value = 0;

void setup() {
  Serial.begin(250000);
}

void loop() {
  Serial.write(value++);
}
