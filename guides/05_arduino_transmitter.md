# Arduino Transmitter

The complete transmitter is [`arduino_mic.ino`](../arduino_mic.ino). The
standalone Test 5 copy is [`05_audio_tx.ino`](../test_guides/code/05_audio_tx.ino).
Both use the same register-level design.

## Hardware connection

```text
MAX4466 VCC  -> Nano 5 V
MAX4466 GND  -> Nano GND
MAX4466 OUT  -> Nano A0
Nano D1/TX   -> STM32 PA10
Nano GND     -> STM32 GND
```

The common ground is required: without the same voltage reference, the STM32
cannot reliably interpret the Nano's logic levels.

## Setup sequence

The sketch configures three independent peripherals:

1. **USART0:** `UBRR0 = 3`, transmitter enabled, 8 data bits, no parity, one
   stop bit.
2. **ADC:** AVcc reference, ADC0 selected, left-adjusted result, ADC clock
   1 MHz. Reading `ADCH` keeps the eight most significant bits.
3. **Timer2:** CTC mode, prescaler 8, `OCR2A = 124`, and compare interrupt
   enabled for an exact 16 kHz sample cadence.

The first ADC conversion is started during setup. On every Timer2 interrupt,
the code reads the conversion completed since the previous tick and starts the
next conversion immediately. The conversion runs in parallel with the rest of
the system instead of blocking the sample interrupt.

## Building a frame

The ISR stores each sample at `frame[2 + frame_index]`. When 32 samples are
available, it writes:

```text
frame[0]  = 0xAA
frame[1]  = sequence++
frame[2..33] = 32 samples
frame[34] = XOR(frame[1..33])
```

The whole frame is pushed into the transmit ring. The sample interrupt then
returns to its fixed-rate work.

## Why transmission uses UDRE interrupts

The sample interrupt runs 16,000 times per second, but the framed stream needs
17,500 bytes per second. Sending one byte directly from the sample ISR cannot
keep up. The USART data-register-empty (`UDRE`) interrupt sends bytes whenever
the hardware is ready, decoupling the 16 kHz sample clock from the 250000-baud
line.

The transmit ring has 256 entries. `tx_push()` never waits inside the Timer2
ISR, because a wait would prevent the UDRE interrupt from running and make the
queue situation worse. If the ring is full, the sketch increments
`tx_dropped` and drops that byte rather than blocking.

## Why the final sketch avoids `Serial`

The first audio transmitter called `Serial.begin()` and also defined
`ISR(USART_UDRE_vect)`. On the Nano, referencing the Arduino `Serial` object
can pull in `HardwareSerial0.cpp`, which defines the same interrupt vector.
The linker then reports:

```text
multiple definition of __vector_19
```

The final sketch configures `UBRR0`, `UCSR0A`, `UCSR0B`, and `UCSR0C` directly
and owns the UDRE vector itself. This removes the duplicate definition while
preserving the required UART format.

## Microphone level

The MAX4466 output is biased around mid-supply, so silence should be close to
sample 128. The ADC is intentionally reduced to eight bits because that is the
format transported by the frame. Set the microphone gain so normal speech does
not stay at 0 or 255. The recorded working range was approximately `peak=190`
and `trough=61`; the earlier 0/255 readings were clipping at the microphone
stage, not a USART problem.

## Upload and observation

1. Select the Arduino Nano and the correct ATmega328P processor/port.
2. Upload the complete sketch, not a fragment of the old sensor sketch.
3. Connect Nano TX to STM32 PA10 and connect the grounds.
4. Do not use the Serial Monitor as a text diagnostic for this binary stream.
5. Use Test 4's separate capture sketch at 115200 baud when adjusting the
   microphone trimmer.

## What to verify on the STM32

The transmitter itself has no text output in the final form. Verification is
performed at the receiver: `frames_ok` should increase continuously,
`csum_err` should remain zero, and `seq_gap` should stop increasing after the
initial startup alignment.
