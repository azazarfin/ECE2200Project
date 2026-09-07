# Audio USART Test Guides

These guides turn [`AUDIO_USART_PLAN.md`](../AUDIO_USART_PLAN.md) into a staged hardware bring-up procedure. The numbered order matters: do not connect the amplifier or speaker until the PWM and filtered waveform have been verified.

| File | Test | Pass condition |
|---|---|---|
| [01_clock_display.md](01_clock_display.md) | STM32 clock and ILI9341 | Display still initializes at 72 MHz |
| [02_usart_sawtooth.md](02_usart_sawtooth.md) | 250000-baud USART link | STM32 sees a contiguous `0..255` pattern |
| [03_pwm_rc_filter.md](03_pwm_rc_filter.md) | PB6 PWM and RC filter | Duty cycle follows the test value; filtered output is safe to probe |
| [04_microphone_capture.md](04_microphone_capture.md) | MAX4466 and Arduino ADC | Arduino produces changing 8-bit samples without clipping |
| [05_audio_pipeline.md](05_audio_pipeline.md) | Framed microphone-to-PWM audio | Voice is recognizable and latency is below 50 ms |
| [06_long_run_drift.md](06_long_run_drift.md) | Continuous stability | At least 60 seconds with no periodic pops and no ORE |
| [07_error_injection.md](07_error_injection.md) | Fault counters | The expected framing/UART counter changes for each fault |

## Shared constants

```text
USART1: 250000 baud, 8 data bits, no parity, 1 stop bit (8N1)
Arduino sample rate: 16 kHz
Samples per frame: 32
Frame size: 35 bytes (0xAA, sequence, 32 samples, XOR checksum)
STM32 PWM: PB6 / TIM4_CH1, 72 MHz / 256 = 281.25 kHz
STM32 playback timer: TIM2 update at 16 kHz
```

All tests require a shared Arduino/STM32 ground. Arduino TX (D1) connects to STM32 PA10. PA8 remains unused because it is reserved for USART1 clock demonstration; this project uses asynchronous USART.

## Complete source files

The full copy/paste sources are in [`code/`](code/):

- `01_clock_display_stm32.c`
- `02_usart_sawtooth.ino` and `02_usart_sawtooth_stm32.c`
- `03_pwm_rc_filter_stm32.c`
- `04_microphone_capture.ino`
- `05_audio_tx.ino` and `05_audio_pipeline_stm32.c`

The production Arduino transmitter is also available directly as [`arduino_mic.ino`](../arduino_mic.ino) at the repository root.

The final STM32 application is available as the repository-root [`main.c`](../main.c). Replace the whole existing CubeIDE `main.c` with it; do not paste fragments into the old `main()`.
The STM32 test files require the existing STM32CubeIDE-generated `main.h`, startup code, and HAL library.
