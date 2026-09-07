# Project Transition

## Starting point

The first project was a low-rate sensor demonstration:

```text
DHT11 -> Arduino Nano -> ASCII text at 9600 baud -> STM32 PA10 -> ILI9341
```

The Arduino sent a line such as `28,74\n`. The STM32 polled for characters,
parsed the comma-separated values, and displayed temperature and humidity.
That design was useful for proving the display and a basic UART connection, but
it did not exercise sustained data movement.

The audio requirement changes the data source and the rate:

```text
MAX4466 -> Arduino ADC -> binary audio frames at 250000 baud
        -> STM32 USART1 -> parser -> audio buffer -> PWM -> speaker
```

The ILI9341 is retained as an instrument panel. It now shows frame count,
sequence gaps, checksum failures, and UART hardware errors. This is important
because speech can hide a small amount of data loss; a counter cannot.

## What changed and why

| Area | Original project | Current project | Reason |
|---|---|---|---|
| Source | DHT11 values | MAX4466 audio samples | Demonstrate a continuous stream |
| Encoding | ASCII text | Binary 8-bit samples | Remove text overhead and preserve exact sample values |
| Baud | 9600 | 250000 | Carry 16 kHz framed audio with margin |
| STM32 clock | Reset HSI behavior | 8 MHz HSE, PLL x9, 72 MHz | Accurate baud and timer timing |
| Receive method | Main-loop polling | USART1 interrupt | Display drawing cannot block byte capture |
| Integrity | No checksum | Sequence plus XOR checksum | Make loss and corruption visible |
| Output | Display text | TIM4 PWM and display statistics | Reconstruct audio while keeping proof of link health |

## Files and ownership

The repository contains both legacy and current sources. They are references,
not files to compile together.

- `arduino_dht11.ino` is the original sensor transmitter.
- `stm32.c` is the earlier sensor-oriented STM32 source.
- `arduino_mic.ino` is the current production transmitter.
- `main.c` is the current complete STM32 application.
- `stm32_audio.c` is another audio-source reference; it must not be compiled
  alongside `main.c` if it also defines `main()`.
- `test_guides/code/` contains complete numbered test replacements.

The CubeIDE-generated support files remain unchanged. A replacement source
includes `main.h`, uses the existing HAL definitions, and supplies its own
`main()`, `Error_Handler()`, display functions, interrupt handlers, and
peripheral setup.

## Replacement workflow

For every STM32 test:

1. Back up the project `main.c`.
2. Copy the complete numbered STM32 source over `main.c`.
3. Build and flash.
4. Verify the pass condition for that test.
5. Restore the backup or replace `main.c` with the next numbered source.

Do not paste only the changed function into an old application. That was the
source of several confusing intermediate states: a new clock with an old
delay, a new receiver with a polling loop, or a test `main()` linked with a
second `main()` from another source file.

## Why the transition was staged

The complete pipeline has several independent timing domains. A blank display,
bad baud rate, clipped ADC, incorrect PWM, and amplifier wiring fault can all
look like "no audio". Tests 1 through 4 isolate those layers before framing
and playback are combined in Test 5. Tests 6 and 7 then reuse the final source
to check long-run stability and deliberately inject errors.
