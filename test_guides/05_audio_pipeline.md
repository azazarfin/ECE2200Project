# Test 5: Framed Audio Pipeline

## Objective

Run the complete Arduino-to-STM32 audio path: 16 kHz, 8-bit samples, 32 samples per frame, 250000 baud, checksum validation, a 512-byte receive ring, and 281.25 kHz PWM on PB6.

## Frame format

```text
byte 0       0xAA
byte 1       sequence number
bytes 2..33  32 samples
byte 34      XOR of bytes 1..33
```

## Complete replacement files

Arduino transmitter: [`arduino_mic.ino`](../arduino_mic.ino) (same complete source is also kept as [`code/05_audio_tx.ino`](code/05_audio_tx.ino))

STM32 receiver/playback application: [`../main.c`](../main.c) (the same source is also kept as [`code/05_audio_pipeline_stm32.c`](code/05_audio_pipeline_stm32.c))

Copy the Arduino file into a new Arduino sketch named `arduino_mic.ino`. Replace the whole existing CubeIDE `main.c` with the repository-root [`main.c`](../main.c). It expects the CubeIDE-generated `main.h`, startup code, and HAL sources. Do not merge this with the old DHT11 polling loop.

## Replacement workflow

1. Back up the project’s current `main.c`.
2. Copy the complete [`code/05_audio_pipeline_stm32.c`](code/05_audio_pipeline_stm32.c) file over the project `main.c` (or use the identical repository-root `main.c`).
3. Build and flash the STM32 project.
4. For Tests 6 and 7, keep this complete audio `main.c` and apply only the temporary change documented by that test. Restore the backup when finished.

The full source files above are the copy/paste versions. The sections below explain the important blocks for debugging.

## Arduino transmitter, for reference

The production transmitter must use the USART data-register-empty interrupt so it can send 17,500 bytes/s. Save the following as `05_audio_tx.ino`.

```cpp
#include <avr/interrupt.h>

volatile uint8_t tx_ring[256];
volatile uint8_t tx_head = 0, tx_tail = 0;
volatile uint8_t frame[35];
volatile uint8_t frame_index = 0;
volatile uint8_t sequence = 0;
volatile uint16_t tx_dropped = 0;

static void tx_push(uint8_t b) {
  uint8_t next = (uint8_t)(tx_head + 1);
  if (next == tx_tail) {             /* never block inside TIMER2 ISR */
    tx_dropped++;
    return;
  }
  tx_ring[tx_head] = b;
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
  frame[2 + frame_index++] = sample;
  if (frame_index == 32) {
    uint8_t checksum = sequence;
    frame[0] = 0xAA;
    frame[1] = sequence++;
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
  ADMUX = (1 << REFS0) | (1 << ADLAR); /* AVcc reference, A0, left-adjusted */
  ADCSRA = (1 << ADEN) | (1 << ADPS2); /* ADC clock = 1 MHz */
  ADCSRA |= (1 << ADSC);               /* first conversion */
  TCCR2A = (1 << WGM21);
  TCCR2B = (1 << CS21);
  OCR2A = 124;
  TIMSK2 = (1 << OCIE2A);
}

void loop() {}
```

## STM32 receive and playback core, for reference only

The following excerpt explains the logic contained in the complete standalone
source; it is not a set of blocks to integrate into the existing `stm32.c`.
Copy [`code/05_audio_pipeline_stm32.c`](code/05_audio_pipeline_stm32.c) over the
project `main.c` (or use the identical repository-root [`../main.c`](../main.c))
and compile only that application source. Keep the USART IRQ at the highest
preemption priority and never draw the ILI9341 from an ISR.

```c
#define RING_SZ 512u
static volatile uint8_t audio_ring[RING_SZ];
static volatile uint16_t ring_head, ring_tail;
volatile uint32_t frames_ok, seq_gap, csum_err, ore_cnt, fe_cnt;
static uint8_t parser[34], parser_pos, expected_seq;

static void frame_feed(uint8_t byte)
{
    static uint8_t state = 0;
    if (state == 0) { if (byte == 0xAA) { state = 1; parser_pos = 0; } return; }
    parser[parser_pos++] = byte;
    if (parser_pos < 34) return;
    uint8_t checksum = 0;
    for (uint8_t i = 0; i < 33; i++) checksum ^= parser[i];
    if (checksum != parser[33]) { csum_err++; state = 0; return; }
    if (parser[0] != expected_seq) seq_gap++;
    expected_seq = (uint8_t)(parser[0] + 1);
    for (uint8_t i = 1; i <= 32; i++) {
        uint16_t next = (uint16_t)((ring_head + 1u) % RING_SZ);
        if (next == ring_tail) break;
        audio_ring[ring_head] = parser[i];
        ring_head = next;
    }
    frames_ok++;
    state = 0;
}

void USART1_IRQHandler(void)
{
    uint32_t sr = USART1->SR;
    if (sr & USART_SR_ORE) { (void)USART1->DR; ore_cnt++; return; }
    if (sr & (USART_SR_FE | USART_SR_NE)) { (void)USART1->DR; fe_cnt++; return; }
    if (sr & USART_SR_RXNE) frame_feed((uint8_t)USART1->DR);
}

void TIM2_IRQHandler(void)
{
    if ((TIM2->SR & TIM_SR_UIF) == 0) return;
    TIM2->SR &= ~TIM_SR_UIF;
    static uint8_t last = 128;
    uint16_t fill = (uint16_t)((ring_head + RING_SZ - ring_tail) % RING_SZ);
    if (fill > (RING_SZ * 3u / 4u)) {
        last = audio_ring[ring_tail]; ring_tail = (ring_tail + 1u) % RING_SZ;
        ring_tail = (ring_tail + 1u) % RING_SZ; /* skip one to slow a fill */
    } else if (fill >= (RING_SZ / 4u)) {
        last = audio_ring[ring_tail]; ring_tail = (ring_tail + 1u) % RING_SZ;
    }
    TIM4->CCR1 = last;
}
```

Configure TIM4 as in [03_pwm_rc_filter.md](03_pwm_rc_filter.md), configure TIM2 with `ARR = 4499`, enable both IRQs, and set USART1 priority above TIM2.

## Pass/fail

Connect the filtered PB6 node to the PAM8403 input through a 10 kOhm series resistor and a 2.2 kOhm shunt resistor to ground. This limits the input to about 18% (-14.9 dB). Start the amplifier volume at minimum and increase it slowly. **Pass:** speech is recognizable, latency is below 50 ms, and the display counters remain stable. **Fail:** stop and debug the counters before increasing volume.

If speech is audible but too quiet, replace the 10 kOhm series resistor with 2.2 kOhm while keeping the 2.2 kOhm shunt. This raises the input to about one-third of the filtered signal. If additional loudness is needed, add about 1.5x software gain around the 128 midpoint before writing the PWM duty cycle. Do not increase the PAM8403 volume to compensate for an overly small input signal; that also amplifies noise.

Do not add a voltage divider between the PAM8403 and speaker. Connect the speaker directly across the PAM8403 bridge-tied output terminals. A divider or ground reference on the amplifier output can overload the amplifier and damage it. A PAM8403 can deliver more power than a 0.5 W speaker is rated for, so do not assume that turning the volume knob to 100% is safe.
