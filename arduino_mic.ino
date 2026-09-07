// ECE 2200: MAX4466 microphone -> framed USART audio transmitter.
// MAX4466 OUT -> A0, VCC -> 5V, GND -> GND.
// Arduino D1/TX -> STM32 PA10; share Arduino and STM32 GND.

#include <avr/interrupt.h>

#define TX_RING_SIZE 256u
#define SAMPLES_PER_FRAME 32u

volatile uint8_t tx_ring[TX_RING_SIZE];
volatile uint8_t tx_head = 0;
volatile uint8_t tx_tail = 0;
volatile uint8_t frame[35];
volatile uint8_t frame_index = 0;
volatile uint8_t sequence = 0;
volatile uint16_t tx_dropped = 0;

static void tx_push(uint8_t byte) {
  uint8_t next = (uint8_t)(tx_head + 1u);
  if (next == tx_tail) {
    /* Never wait inside TIMER2_COMPA_vect; UDRE cannot run until it returns. */
    tx_dropped++;
    return;
  }
  tx_ring[tx_head] = byte;
  tx_head = next;
  UCSR0B |= _BV(UDRIE0);
}

ISR(USART_UDRE_vect) {
  if (tx_tail == tx_head) {
    UCSR0B &= (uint8_t)~_BV(UDRIE0);
    return;
  }
  UDR0 = tx_ring[tx_tail++];
}

ISR(TIMER2_COMPA_vect) {
  uint8_t sample = ADCH;              /* ADLAR gives an 8-bit sample */
  ADCSRA |= (1 << ADSC);              /* start the next conversion */
  frame[2u + frame_index++] = sample;

  if (frame_index == SAMPLES_PER_FRAME) {
    uint8_t checksum;
    frame[0] = 0xAA;
    frame[1] = sequence++;
    checksum = frame[1];
    for (uint8_t i = 2; i < 34; i++) checksum ^= frame[i];
    frame[34] = checksum;

    for (uint8_t i = 0; i < 35; i++) tx_push(frame[i]);
    frame_index = 0;
  }
}

void setup() {
  UBRR0 = (F_CPU / 16UL / 250000UL) - 1UL;
  UCSR0A = 0;
  UCSR0B = (1 << TXEN0);
  UCSR0C = (1 << UCSZ01) | (1 << UCSZ00);

  ADMUX = (1 << REFS0) | (1 << ADLAR); /* AVcc reference, ADC0 */
  ADCSRA = (1 << ADEN) | (1 << ADPS2); /* ADC clock = 1 MHz */
  ADCSRA |= (1 << ADSC);               /* first conversion */

  TCCR2A = (1 << WGM21);               /* CTC mode */
  TCCR2B = (1 << CS21);                /* Timer2 prescaler = 8 */
  OCR2A = 124;                         /* 16 kHz sample interrupt */
  TIMSK2 = (1 << OCIE2A);
}

void loop() {
}
