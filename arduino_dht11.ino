// ECE 2200 Project - Arduino Nano DHT11 Temperature & Humidity Sensor
// Reads DHT11 (digital), sends temp,humidity to STM32 via UART (9600 baud)
// Connect: Arduino TX (pin 1) -> STM32 PA10 (UART1 RX)
//          Arduino GND        -> STM32 GND
//          DHT11: VCC -> 5V, DATA -> D3, GND -> GND

#define DHT_PIN 3

// Read DHT11 raw 40-bit data
bool readDHT11(uint8_t &humidity, uint8_t &temperature) {
  uint8_t data[5] = {0};

  // Send start signal: pull LOW for 20ms, then release
  pinMode(DHT_PIN, OUTPUT);
  digitalWrite(DHT_PIN, LOW);
  delay(20);
  digitalWrite(DHT_PIN, HIGH);
  delayMicroseconds(30);
  pinMode(DHT_PIN, INPUT);

  // Wait for DHT11 response: LOW 80us + HIGH 80us
  unsigned long timeout;

  timeout = micros();
  while (digitalRead(DHT_PIN) == LOW) {
    if (micros() - timeout > 100) break;
  }
  timeout = micros();
  while (digitalRead(DHT_PIN) == HIGH) {
    if (micros() - timeout > 100) break;
  }

  // Read 40 bits (5 bytes)
  for (uint8_t i = 0; i < 40; i++) {
    timeout = micros();
    while (digitalRead(DHT_PIN) == LOW) {
      if (micros() - timeout > 70) return false;
    }

    unsigned long start = micros();
    timeout = start;
    while (digitalRead(DHT_PIN) == HIGH) {
      if (micros() - timeout > 100) return false;
    }

    if ((micros() - start) > 40) {
      data[i / 8] |= (1 << (7 - (i % 8)));
    }
  }

  // Verify checksum
  uint8_t checksum = data[0] + data[1] + data[2] + data[3];
  if (checksum != data[4]) return false;

  humidity = data[0];
  temperature = data[2];
  return true;
}

void setup() {
  Serial.begin(9600);
  delay(2000);
}

void loop() {
  uint8_t humidity, temperature;

  if (readDHT11(humidity, temperature)) {
    // Send as "temp,humidity" (e.g. "28,74")
    Serial.print(temperature);
    Serial.print(",");
    Serial.println(humidity);
  }

  delay(2000);
}
