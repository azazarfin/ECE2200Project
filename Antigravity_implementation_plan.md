# Historical Draft: Real-Time Audio Passthrough

> **Superseded.** This document records the first proposed MAX9814/8 kHz/
> 115200-baud/PA8 design. It is retained for project history only. The active
> implementation uses the MAX4466, 16 kHz framed USART at 250000 baud, PB6
> PWM, and the complete sources and guides linked from [`README.md`](README.md).

## Goal

Replace the DHT11 sensor + ILI9341 display with a **real-time audio pipeline**: a microphone captures sound on the Arduino Nano, which streams raw audio samples over UART to the STM32, which plays them through a PWM output into an amplifier and speaker — all with minimal latency.

```mermaid
graph LR
    MIC["🎤 MAX9814<br>Mic Module"] -->|"Analog → A0"| ARD["Arduino Nano<br>(8 kHz ADC sampling)"]
    ARD -->|"UART 115200<br>raw 8-bit samples"| STM["STM32F103<br>(PWM audio output)"]
    STM -->|"PA8 PWM"| RC["RC Filter<br>1KΩ + 100nF"]
    RC -->|"Smoothed analog"| AMP["PAM8403<br>Amplifier"]
    AMP --> SPK["🔊 Speaker<br>8Ω 0.5W"]
```

## Open Questions

> [!IMPORTANT]
> **Keep or remove the TFT display?** The current code dedicates PA2, PA3, PA4, PA5, PA7 to the ILI9341. If you want to keep the display (e.g., showing "AUDIO ACTIVE" status), some of this code stays. If fully replacing, all display code is removed. **The plan below assumes full replacement** — let me know if you want to keep it.

> [!IMPORTANT]
> **Keep or remove the LM35 code?** The [`arduino_lm35.ino`](arduino_lm35.ino) is already marked legacy. I'll leave it untouched as a reference file.

---

## Hardware: New Components & Wiring

### Bill of Materials (new parts only)

| # | Component | Qty | Notes |
|---|---|---|---|
| 1 | MAX9814 Electret Mic Module | 1 | Analog output, auto gain control. ~$3 |
| 2 | PAM8403 Amplifier Module | 1 | 2×3W, 5V powered. ~$1.50 |
| 3 | 8Ω 0.5W Speaker | 1 | ~$0.50 |
| 4 | 1KΩ Resistor | 1 | RC filter |
| 5 | 100nF (0.1µF) Ceramic Capacitor | 1 | RC filter |

### Wiring Diagram

#### Mic Module → Arduino Nano
| MAX9814 Pin | Arduino Pin | Notes |
|---|---|---|
| VCC | 5V | Power |
| GND | GND | |
| OUT | **A0** | Analog audio signal (biased at ~VCC/2 ≈ 2.5V) |
| GAIN | Unconnected | Default 60dB gain |

#### Arduino → STM32 (same physical wires, faster baud)
| Arduino Pin | STM32 Pin | Notes |
|---|---|---|
| TX (Pin 1) | PA10 (UART1 RX) | Now at **115200 baud** instead of 9600 |
| GND | GND | Common ground |

#### STM32 → RC Filter → Amplifier → Speaker
```
STM32 PA8 ──── 1KΩ ────┬──── PAM8403 "IN" ──── Speaker (+/-)
(TIM1 PWM)              │
                      100nF
                        │
                       GND ──── PAM8403 "GND"
                                PAM8403 "VCC" ──── 5V supply
```

---

## Proposed Changes

### Arduino Nano — Microphone Capture

#### [NEW] `arduino_mic.ino`

New sketch that replaces `arduino_dht11.ino` as the active Arduino code. Core logic:

1. **Setup**: Configure UART at 115200 baud. Set up Timer2 interrupt at 8 kHz for precise sampling.
2. **Timer ISR (8 kHz)**: Each tick reads ADC on A0, scales the 10-bit result to 8-bit (>> 2), and writes it directly to the UART data register.
3. **Main loop**: Empty (all work done in ISR).

Key design decisions:
- **8 kHz sample rate**: Telephone-quality audio. Nyquist limit = 4 kHz, which captures intelligible speech. Higher rates (e.g., 16 kHz) would exceed UART bandwidth and stress the Arduino ADC.
- **8-bit depth**: Arduino ADC is 10-bit, but we discard the bottom 2 bits. 8-bit audio is sufficient for speech and keeps the data rate at exactly 8,000 bytes/sec (fits comfortably in 115200 baud ≈ 11,520 bytes/sec).
- **Timer-driven sampling**: Using a hardware timer interrupt instead of `delay()` guarantees consistent 125 µs intervals between samples, preventing pitch distortion.
- **Direct register ADC**: Use `ADCSRA`/`ADMUX` registers for faster reads (~15 µs vs ~104 µs for `analogRead()`), ensuring we finish well within the 125 µs window.

---

### STM32F103 — PWM Audio Playback

#### [MODIFY] [`stm32.c`](stm32.c)

Major rewrite. The overall structure becomes:

1. **Remove**: All ILI9341 display code (font table, SPI bit-bang, draw functions, display init) — ~270 lines removed.
2. **Keep**: `UART1_Init()` (modified for 115200 baud), `UART1_ReadByte()`, `delay_ms()`, basic GPIO init, `Error_Handler()`.
3. **Add**: 
   - **TIM1 PWM init** on PA8 — 31.25 kHz PWM frequency (8 MHz / 256), 8-bit resolution (ARR=255).
   - **Ring buffer** (256 bytes) — UART fills it, playback timer drains it. Decouples receive and playback timing.
   - **TIM2 interrupt at 8 kHz** — every 125 µs, pops one sample from the ring buffer and sets `TIM1->CCR1` to update the PWM duty cycle.
   - **UART1 RX interrupt** — instead of polling, use RXNE interrupt to push each received byte into the ring buffer immediately.

Key design decisions:
- **Ring buffer**: Critical for smooth playback. Without it, any jitter in UART byte arrival would cause audio glitches. The buffer absorbs timing variations. 256 bytes = 32 ms of buffering at 8 kHz.
- **Two separate timers**: TIM1 generates the high-frequency PWM carrier (31.25 kHz, inaudible). TIM2 triggers an interrupt at 8 kHz to update the PWM duty cycle with the next audio sample. These are independent.
- **PWM frequency (31.25 kHz)**: Above the ~20 kHz human hearing limit, so the carrier itself is inaudible. The RC filter removes it anyway, leaving only the audio-frequency content.
- **UART interrupt vs polling**: The current code polls `USART1->SR` in the main loop. For audio, we need the UART RX interrupt (`RXNE`) to avoid missing bytes. At 115200 baud, a new byte arrives every ~87 µs — polling could miss bytes if the playback timer ISR is executing.

---

### README Update

#### [MODIFY] [`README.md`](README.md)

Update system overview diagram, component table, wiring tables, file descriptions, and communication protocol section to reflect the mic/speaker architecture.

---

## Verification Plan

### Manual Verification

1. **UART link test**: Before connecting the mic, have the Arduino send a known repeating pattern (e.g., a sawtooth ramp 0→255) at 115200. Verify STM32 receives correct values by toggling an LED based on value.
2. **PWM output test**: Before connecting the amplifier, probe PA8 with a multimeter or oscilloscope. Verify PWM duty cycle changes when dummy data is fed.
3. **End-to-end audio test**: Speak into the mic → hear your voice from the speaker. Verify:
   - Audio is recognizable (not garbled)
   - Latency is <50 ms (imperceptible delay)
   - No loud buzzing or whining (which would indicate PWM carrier leaking through the RC filter)
4. **Stress test**: Clap loudly near the mic — verify no distortion or buffer overflow (audio should clip cleanly, not produce random noise).
