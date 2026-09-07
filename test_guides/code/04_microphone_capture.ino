// Test 4: MAX4466 ADC capture and peak meter.
// MAX4466 OUT -> A0, VCC -> 5V, GND -> GND.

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
  delay(250);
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
