// ECE 2200 Project - Arduino Nano LM35 Temperature Sensor
// Reads LM35, filters noise, sends temperature to STM32 via UART (9600 baud)
// Connect: Arduino TX (pin 1) -> STM32 PA10 (UART1 RX)
//          Arduino GND        -> STM32 GND
// NOTE: Use a voltage divider (1K + 2K) on TX if STM32 is 3.3V

const int sensorPin = A0;
const int numSamples = 50;
const float CALIBRATION_OFFSET = -10.0;  // Adjust based on your sensor
const float MAX_JUMP = 3.0;

float lastTemp = -999.0;

void setup() {
  Serial.begin(9600);          // Must match STM32 UART1 baud rate
  analogReference(INTERNAL);   // 1.1V reference for better LM35 resolution

  // Let ADC reference settle
  for (int i = 0; i < 10; i++) {
    analogRead(sensorPin);
    delay(10);
  }
}

void sortArray(int arr[], int size) {
  for (int i = 0; i < size - 1; i++)
    for (int j = i + 1; j < size; j++)
      if (arr[j] < arr[i]) { int t = arr[i]; arr[i] = arr[j]; arr[j] = t; }
}

float readTemperature() {
  int raw[numSamples], valid[numSamples];
  int validCount = 0;

  // Collect samples with ADC settling reads
  for (int i = 0; i < numSamples; i++) {
    analogRead(sensorPin);       // Discard (settling)
    delayMicroseconds(500);
    raw[i] = analogRead(sensorPin);
    delay(5);
  }

  // Filter out zero/noise-floor readings
  for (int i = 0; i < numSamples; i++) {
    if (raw[i] > 2)
      valid[validCount++] = raw[i];
  }

  if (validCount < 3) return -999.0;

  // Sort and use IQR (middle 50%) to reject outliers
  sortArray(valid, validCount);
  int q1 = validCount / 4;
  int q3 = (3 * validCount) / 4;

  long sum = 0;
  int count = 0;
  for (int i = q1; i <= q3; i++) {
    sum += valid[i];
    count++;
  }

  float avgADC = (float)sum / count;
  return (avgADC * (1.1 / 1023.0) * 100.0) + CALIBRATION_OFFSET;
}

void loop() {
  float temp = readTemperature();

  if (temp < -998.0) {
    // Sensor disconnected — don't send anything
    delay(2000);
    return;
  }

  if (lastTemp < -998.0) {
    // First valid reading
    lastTemp = temp;
  } else if (abs(temp - lastTemp) > MAX_JUMP) {
    // Outlier — skip this reading
    delay(2000);
    return;
  } else {
    lastTemp = temp;
  }

  // Send just the number (e.g. "29.6") — STM32 already draws "C" on screen
  Serial.println(temp, 1);

  delay(2000);
}
