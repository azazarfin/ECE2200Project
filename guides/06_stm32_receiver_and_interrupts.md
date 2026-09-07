# STM32 Receiver and Interrupts

The complete STM32 implementation is [`main.c`](../main.c). The copy used by
the numbered final-pipeline test is
[`05_audio_pipeline_stm32.c`](../test_guides/code/05_audio_pipeline_stm32.c).
The source includes the display driver, all initialization, both interrupt
handlers, the parser, and `Error_Handler()`.

## Initialization order

`main()` performs these steps:

1. `HAL_Init()` starts the HAL time base.
2. `SystemClock_Config_72MHz()` selects HSE 8 MHz through PLL x9.
3. GPIOA configures the ILI9341 pins.
4. `UART1_Init()` enables USART1, PA10 RX, RX/error interrupts, and priority 0.
5. `AudioPwm_Init()` enables PB6/TIM4_CH1.
6. `AudioTimer_Init()` enables TIM2 update interrupts at 16 kHz, priority 1.
7. The ILI9341 is reset and the initial title/statistics screen is drawn.
8. The main loop refreshes statistics approximately once per second.

The display is initialized after the timing-critical peripherals so incoming
bytes can be serviced as soon as the application starts. Display drawing itself
remains in the main loop.

## USART1 configuration

The receiver writes the exact 72 MHz divisor for 250000 baud and enables:

```text
UE       USART enable
RE       receiver enable
RXNEIE   receive-not-empty interrupt
PEIE     parity/error interrupt path
EIE      noise/framing/overrun interrupt path
```

The data format is the hardware reset default for 8N1. No synchronous clock is
used.

## The status-before-data rule

The STM32F1 USART requires the status register to be read before the data
register when clearing receive errors. The handler begins with:

```c
uint32_t sr = USART1->SR;
```

It then checks ORE, FE, and NE, reads `USART1->DR` to clear the active error,
increments the matching counter, and returns. If no error is present but RXNE
is set, it reads the data register once and feeds that byte to the parser.

This order matters especially for ORE. At 250000 baud a new byte arrives every
40 us. If the data register is not serviced in time, ORE sets and the receiver
can stop accepting new data until the required status/data read sequence clears
it. The counter is useful only because the handler clears the condition and
continues.

## Why polling was removed

The bit-banged ILI9341 driver sends many GPIO transitions per character. A
polling loop that updates the screen can spend longer than one 40 us UART byte
interval away from USART1. The result was a rapidly increasing error count.
Interrupt-driven reception moves the byte-critical work out of the display
path. The main loop is now free to redraw the screen without losing the stream.

## Parser and buffer handoff

`frame_feed()` hunts for `0xAA`, collects 34 following bytes, validates the XOR,
checks the sequence, and copies samples 1 through 32 of the frame body into the
512-byte audio ring. A valid frame increments `frames_ok`; a bad checksum
increments `csum_err` and resets the parser to hunt mode.

The old polling helper that returned `0` when no byte was available cannot be
reused for audio. Zero is a legitimate sample value, so a sentinel-based API
would silently discard valid samples and corrupt frame alignment.

## Playback timer and priorities

TIM2 updates at 16 kHz. Its handler checks the ring fill:

- normal fill: pop one sample;
- high fill: pop the current sample and one extra sample to catch up;
- low fill: retain the previous sample until data returns.

The selected value is written to `TIM4->CCR1`. The ring policy compensates for
small independent-clock differences without a blocking synchronization scheme.

USART1 is priority 0 and TIM2 is priority 1. A receive byte therefore preempts
the playback update when both are pending. Neither interrupt calls the display
driver.

## Display statistics

The display keeps the title and roll numbers from the earlier project, then
shows:

```text
USART1 250000 8N1
Frames OK <count>
Seq gaps <count>
Checksum <count>
ORE FE NE <ore>/<fe>/<ne>
```

Because the values are read from `volatile` counters in the main loop, they are
diagnostic snapshots rather than a synchronized transaction. A changing frame
count with zero errors is the expected healthy state.

## Build rule

Only one source with `main()` may be compiled. Copy the numbered source over
the CubeIDE project's `main.c`; do not add it while also compiling an old
`stm32.c` or `stm32_audio.c` that defines another application entry point.
