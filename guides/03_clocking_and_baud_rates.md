# Clocking and Baud Rates

The USART is asynchronous: the Arduino and STM32 do not share a clock wire.
Each side measures the same serial bit time from its own oscillator. Choosing
divisors that are exact, and keeping the oscillators accurate, is therefore a
central part of the design.

## STM32 system clock

The STM32F103 starts from its internal 8 MHz HSI unless the application changes
the clock tree. The current sources configure:

```text
HSE = 8 MHz crystal
PLL multiplier = 9
SYSCLK/HCLK = 8 MHz * 9 = 72 MHz
APB1 = HCLK / 2 = 36 MHz
APB2 = HCLK = 72 MHz
```

On STM32F1, a timer on an APB bus whose prescaler is greater than one receives
twice the APB bus frequency. Therefore TIM2 and TIM4 still see 72 MHz even
though APB1 itself is 36 MHz. This detail is why the timer equations below use
72 MHz.

The clock setup must run after `HAL_Init()`. `HAL_RCC_ClockConfig()` updates the
HAL timing base, so `HAL_Delay()` continues to represent milliseconds after the
clock switch.

## Why the old delay failed

The original display code used a calibrated busy loop. A loop calibrated at
8 MHz runs about nine times faster after the CPU is changed to 72 MHz. The
ILI9341 reset and wake-up delays then become too short, producing a blank or
partially initialized display. The current files route those delays through
`HAL_Delay()` instead.

## Arduino USART divisor

The ATmega328P runs at 16 MHz. In normal asynchronous mode:

```text
UBRR0 = F_CPU / (16 * baud) - 1
      = 16,000,000 / (16 * 250,000) - 1
      = 3
```

The divisor is an integer, so the generated baud is exactly 250000 baud for a
nominal 16 MHz clock.

The transmitter configures USART0 registers directly. It sets TX enable,
8 data bits, no parity, and one stop bit. It does not call `Serial.begin()` in
the final audio transmitter.

## STM32 USART divisor and BRR encoding

USART1 uses the 72 MHz APB2 clock. With oversampling by 16, the effective BRR
calculation has two steps:

```text
USARTDIV = 72,000,000 / (16 * 250,000) = 18
BRR      = 16 * USARTDIV = 288 = 0x120
```

The STM32 sources write `USART1->BRR = 72000000u / 250000u`, which produces the
same encoded value (`288`). Both ends therefore target the same bit period
without rounding. Calling `288` the `USARTDIV` would be imprecise: `18` is the
USART divider and `288` is its BRR representation for this configuration.

Each 8N1 byte contains one start bit, eight data bits, and one stop bit:

```text
10 bits / 250000 bits per second = 40 us per byte
```

## Why 250000 instead of 115200

The selected baud is not arbitrary. At 115200 baud, the Arduino divisor must be
rounded. Using double-speed mode gives:

```text
UBRR = 16,000,000 / (8 * 115200) - 1 = 16.36... -> 16
```

That produces about 117647 baud, roughly +2.1 percent. A crystal-to-crystal
250000 link avoids spending that error budget and is easy to explain in a
demonstration.

## Throughput budget

The transmitter sends 32 samples plus three protocol bytes per frame:

```text
35 bytes/frame * 16,000 samples/second / 32 samples/frame
= 17,500 bytes/second
```

An 8N1 link carries 25,000 bytes/second at 250000 baud:

```text
250,000 / 10 = 25,000 bytes/second
17,500 / 25,000 = 70 percent utilization
```

That leaves line-rate margin for the transmit ring buffer and interrupt
latency. Sending one byte from the 16 kHz sample ISR would only provide 16,000
byte opportunities per second, so the final transmitter uses the UDRE
interrupt to send the full 17,500-byte rate.

## Audio and timer rates

The Arduino Timer2 CTC setup uses a prescaler of 8 and `OCR2A = 124`:

```text
16,000,000 / (8 * (124 + 1)) = 16,000 Hz
```

The STM32 playback timer uses TIM2 with `PSC = 0` and `ARR = 4499`:

```text
72,000,000 / (4499 + 1) = 16,000 Hz
```

TIM4 generates the PWM carrier with `PSC = 0` and `ARR = 255`:

```text
72,000,000 / (255 + 1) = 281.25 kHz
```

The 8-bit duty value is the reconstructed audio sample. The RC filter removes
most of the 281.25 kHz carrier while retaining the speech-band variation.

## Independent clocks and drift

The two 16 kHz timers are derived from separate oscillators. Even if both are
configured with exact integer divisors, their frequencies can differ slightly.
The 512-byte ring buffer supplies about 32 ms of audio storage. HSE crystal
accuracy makes the drift slow enough for the adaptive hold/skip policy to keep
the buffer from reaching an extreme during the demonstrated run.

The design does not use synchronous USART. On this STM32F103, synchronous mode
is master-oriented, while the data flow would require the STM32 to receive an
external clock from the Arduino. PA8 is therefore left free as the documented
`USART1_CK` constraint.
