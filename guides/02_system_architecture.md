# System Architecture

## Signal path

```text
MAX4466 OUT
    |
    v
Arduino Nano A0 -- Timer2 ADC sampling at 16 kHz
    |
    +-- USART0 TX, 250000 baud, 8N1
            |
            v
STM32 PA10 / USART1 RX interrupt
    |
    +-- frame parser: sync, sequence, samples, XOR checksum
    |
    +-- 512-byte audio ring buffer
    |
    +-- TIM2 update interrupt at 16 kHz
            |
            v
STM32 PB6 / TIM4_CH1, 8-bit PWM at 281.25 kHz
    |
    v
2.2 kOhm series resistor -> 10 nF to ground -> amplifier input network
    |
    v
PAM8403 -> 8 ohm speaker

STM32 bit-banged SPI pins PA2, PA3, PA4, PA5, PA7 -> ILI9341 statistics display
```

The Arduino and STM32 must share ground. The data direction is Arduino D1/TX
to STM32 PA10/RX. PA8 is intentionally unused because it is the USART1 clock
pin, and this project uses asynchronous USART.

## Software layers

### 1. Sample acquisition

The MAX4466 produces an analog waveform biased around the ADC midpoint. The
Arduino timer starts an ADC conversion every 62.5 us. The top eight bits are
stored as one unsigned sample, so silence is near 128 and speech moves above
and below that midpoint.

### 2. Transport

Thirty-two samples are grouped into one 35-byte frame. A transmit ring buffer
and the USART data-register-empty interrupt keep the UART busy at its natural
line rate. The sampling interrupt never waits for a byte to leave the UART.

### 3. Receive and validate

The STM32 USART interrupt services each received byte. It feeds a small parser
state machine. Only a frame with a valid XOR checksum is counted as `frames_ok`.
The sequence byte is compared with the previous frame to count gaps.

### 4. Playback

TIM2 requests one sample every 62.5 us. The sample becomes the TIM4 duty value.
The ring buffer absorbs short differences between the independent Arduino and
STM32 clocks. When the buffer is unusually full, the current implementation
skips one stored sample; when it is low, it holds the last value. A single
repeat or skip is less damaging than an empty or overflowing buffer.

### 5. Instrumentation

The main loop redraws the display about once per second. It does not perform
USART parsing, PWM updates, or other time-critical work. The visible counters
are therefore a low-rate observation of high-rate interrupt activity.

## Interrupt ownership

| Activity | Owner | Why |
|---|---|---|
| Arduino ADC sample | `TIMER2_COMPA_vect` | Fixed 16 kHz sampling cadence |
| Arduino TX byte | `USART_UDRE_vect` | Sends whenever the hardware is ready |
| STM32 receive byte | `USART1_IRQHandler` | Prevents a slow display update from losing bytes |
| STM32 playback sample | `TIM2_IRQHandler` | Fixed output cadence |
| Display drawing | STM32 main loop | Bit-banged SPI is too slow for an ISR |

On the STM32, USART1 has preempt priority 0 and TIM2 has priority 1. That
ordering gives the receive path first access when a byte arrives.

## Why the display remains

At 250000 baud, one byte is only 40 us wide. A missing byte produces roughly
62.5 us of damaged audio after reconstruction, which is difficult to hear.
The display converts that invisible failure into a visible counter and also
proves that the STM32 is still running its application loop.
