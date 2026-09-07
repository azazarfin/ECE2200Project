# Test 4: MAX4466 Microphone Capture

## Objective

Verify the microphone and Arduino ADC independently of USART and audio playback. The MAX4466 output is biased around mid-supply, so silence should produce a value near the middle of the 8-bit range.

## Wiring

```text
MAX4466 VCC -> Arduino 5V
MAX4466 GND -> Arduino GND
MAX4466 OUT -> Arduino A0
```

Keep the gain trimmer low initially. Do not connect the amplifier yet.

## Complete replacement sketch

Upload [`code/04_microphone_capture.ino`](code/04_microphone_capture.ino) to the Arduino Nano. It is the complete sketch for this test, including Timer2 setup, 16 kHz sampling, and the serial peak meter.

## Code, for reference

Save as `04_microphone_capture.ino`. Open the Serial Monitor at 115200 baud. The sketch samples at 16 kHz using Timer2 and reports a slower peak meter so the serial monitor does not disturb the sampling ISR.

```cpp
volatile uint8_t peak = 0;
volatile uint8_t trough = 255;
volatile uint32_t sample_count = 0;

ISR(TIMER2_COMPA_vect) {
  uint8_t sample = ADCH;              // ADLAR gives the top 8 bits directly
  ADCSRA |= (1 << ADSC);               // start the next conversion
  if (sample > peak) peak = sample;
  if (sample < trough) trough = sample;
  sample_count++;
}

void setup() {
  Serial.begin(115200);
  ADMUX = (1 << REFS0) | (1 << ADLAR); /* AVcc reference, A0, left-adjusted */
  ADCSRA = (1 << ADEN) | (1 << ADPS2); /* ADC clock = 16 MHz / 16 */
  ADCSRA |= (1 << ADSC);               /* first conversion */
  TCCR2A = (1 << WGM21);
  TCCR2B = (1 << CS21);                /* Timer2 prescaler = 8 */
  OCR2A = 124;                         /* 16 kHz */
  TIMSK2 = (1 << OCIE2A);
}

void loop() {
  noInterrupts();
  uint16_t hi = peak;
  uint16_t lo = trough;
  uint32_t count = sample_count;
  peak = 0;
  trough = 255;
  interrupts();

  Serial.print(count);
  Serial.print(" peak=");
  Serial.print(hi);
  Serial.print(" trough=");
  Serial.println(lo);
  delay(250);
}
```

## Pass/fail

**Pass:** with silence, `peak` and `trough` stay close around the 128 midpoint; speaking or clapping widens the range without constantly reaching 0 or 255. A good target for normal speech is approximately `peak 190-235` and `trough 40-90`.

**Fail:** a fixed value suggests power/ground or OUT wiring trouble. Values pinned at 0 and/or 255 during speech indicate clipping; reduce the MAX4466 gain.

## Gain adjustment

1. Keep the Serial Monitor open at 115200 baud.
2. Speak normally at the intended microphone distance while watching `peak` and `trough`.
3. If either value reaches 0 or 255, turn the MAX4466 trimpot a small amount to reduce gain. The correct direction is the one that lowers the peak-to-trough spread; do not force the trimmer.
4. Repeat until normal speech stays below 255 and above 0. Occasional peaks around 240-250 are acceptable, but sustained readings at either rail are not.
5. Claps may still clip briefly; judge the setting using normal speech.

## Recorded hardware result

**Passed:** after reducing the MAX4466 gain, silence remained centered near 128 and normal speech reached approximately `peak=190` and `trough=61` without clipping. The sample count increased by 4,007 samples every 250 ms, confirming approximately 16.03 kHz sampling.
