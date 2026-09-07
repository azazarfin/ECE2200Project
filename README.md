# ECE 2200 Audio over USART

**Roll: 59, 60, 61**

This project demonstrates a real-time microphone-to-speaker link between an
Arduino Nano and an STM32F103. The main subject is the USART implementation:
both microcontrollers sample, transmit, receive, validate, buffer, and replay
audio while the ILI9341 display reports link health.

The original DHT11 temperature/humidity project is preserved as
[`Old_Readme.md`](Old_Readme.md). The active project is the audio system
described below.

## USART: how it works

### UART and USART

UART means Universal Asynchronous Receiver/Transmitter. USART means Universal
Synchronous/Asynchronous Receiver/Transmitter. The STM32 peripheral is called a
USART, but this project uses its **asynchronous** mode, so no clock wire is
sent between the boards. The Arduino and STM32 each recover the bit timing from
their own oscillator.

The connection uses two signal roles:

```text
Arduino TX  ----------------->  STM32 RX
Arduino GND ------------------  STM32 GND
```

TX and RX are crossed because one side transmits while the other receives. A
shared ground is mandatory: it gives both boards the same voltage reference.

### What one USART byte contains

The line is normally idle HIGH. For an `8N1` byte, the transmitter sends:

```text
idle HIGH | start LOW | 8 data bits, least-significant bit first | stop HIGH
```

`8N1` means:

- `8`: eight data bits;
- `N`: no parity bit;
- `1`: one stop bit.

Every byte therefore consumes ten serial bit times: one start bit, eight data
bits, and one stop bit. The receiver detects the falling start edge, samples
the eight data-bit intervals using its local clock, checks the stop interval,
and places the reconstructed byte in its receive register.

USART does not send a separate clock in this mode. Instead, both ends must be
configured for the same baud rate and must have sufficiently accurate clocks.
The receiver resynchronizes at each start bit, but a large frequency mismatch
can move the final sample outside the stop-bit window and cause a framing error.

### Baud rate and byte time

Baud rate is the number of serial bits per second. With 8N1, the useful byte
rate is approximately:

```text
byte rate = baud / 10
```

For this project:

```text
250000 baud / 10 = 25000 bytes per second
one byte = 10 / 250000 = 40 us
```

That 40 us deadline explains why the STM32 receive path is interrupt-driven.
A display update or other blocking operation longer than one byte interval can
allow the USART data register to be overwritten.

### Why this project uses 250000 baud

The selected rate divides cleanly from both microcontroller clocks.

On the Arduino Nano, the ATmega328P clock is 16 MHz and normal asynchronous
USART mode uses:

```text
UBRR0 = F_CPU / (16 * baud) - 1
      = 16000000 / (16 * 250000) - 1
      = 3
```

On the STM32, the USART1 clock is 72 MHz after the HSE/PLL setup. For the
normal oversampling-by-16 mode, the peripheral first computes `USARTDIV`, then
stores that value in the mantissa/fraction encoding called `BRR`:

```text
USARTDIV = 72000000 / (16 * 250000) = 18
BRR      = 16 * USARTDIV = 288 = 0x120
```

Both divisors are exact integers, so the configured rate is exactly 250000
baud for nominal clocks. The source assignment
`USART1->BRR = 72000000u / 250000u` is therefore correct for this exact case:
it writes `288` (`0x120`) after the `16 * USARTDIV` encoding is accounted for.
At 115200 baud, the Arduino divisor would have to be rounded (`16.36...` in
double-speed mode), producing about 117647 baud and using roughly 2.1 percent
of the error budget unnecessarily.

### Clock tree behind the STM32 USART

The STM32 starts with its internal 8 MHz HSI unless the application changes the
clock tree. The active firmware selects:

```text
8 MHz HSE crystal -> PLL x9 -> 72 MHz SYSCLK/HCLK
APB1 = 36 MHz
APB2 = 72 MHz     (USART1 is here)
```

The 72 MHz APB2 clock is the source used for the USART1 divisor. APB1 is set to
36 MHz to stay within the STM32F103 bus limit. Because the APB1 prescaler is
greater than one, STM32F1 timers on APB1 receive a doubled 72 MHz timer clock.

The HSE clock also fixes a display timing problem. The old application used a
busy-loop delay calibrated for 8 MHz; at 72 MHz that delay became about nine
times too short. The active sources use `HAL_Delay()`, whose SysTick timing is
updated by the HAL clock configuration.

### USART errors and interrupt servicing

The STM32 USART can report:

- **ORE (overrun):** a new byte arrived before the previous byte was read;
- **FE (framing error):** the expected stop-bit level was not sampled;
- **NE (noise error):** the receiver detected an unstable/noisy sample.

The active handler reads `USART1->SR` first and then reads `USART1->DR`. On the
STM32F1 this order is required to clear receive errors correctly, especially
ORE. USART1 has NVIC priority 0, while the 16 kHz playback timer has priority
1, so a receive event gets first access when both interrupts are pending.

The display shows these counters so the demonstration proves more than audible
speech. A small dropped byte may be hard to hear, but it is visible as a
sequence, checksum, or hardware-error count.

## System at a glance

```text
MAX4466 microphone
       |
       v
Arduino Nano A0
  16 kHz, 8-bit ADC
       |
       v
Arduino USART0 TX, 250000 baud, 8N1
       |
       v
STM32 PA10 / USART1 RX interrupt
       |
       +--> frame parser --> 512-byte ring buffer --> TIM2 at 16 kHz
                                                        |
                                                        v
                                         TIM4_CH1 / PB6 PWM at 281.25 kHz
                                                        |
                                                        v
                                      2.2 kOhm + 10 nF RC filter -> PAM8403
                                                        |
                                                        v
                                                     speaker

STM32 PA2, PA3, PA4, PA5, PA7 -> bit-banged ILI9341 statistics display
```

The display is intentionally retained from the earlier project. It reports
the high-rate link state while the main loop performs only low-rate drawing.

## Main hardware

| Part | Role |
|---|---|
| Arduino Nano / ATmega328P | ADC sampling and USART transmitter |
| MAX4466 microphone module | Analog microphone with adjustable gain |
| STM32F103C8T6 | USART receiver, parser, buffer, PWM playback |
| ILI9341 240x320 display | Live title and USART statistics |
| PAM8403 amplifier | Drives the speaker from the filtered signal |
| 8 ohm, 0.5 W speaker | Demonstration audio output |
| 2.2 kOhm resistor + 10 nF ceramic capacitor | PWM low-pass filter |
| 10 kOhm + 2.2 kOhm resistors | Optional amplifier-input attenuator |

### Pin map

| Device pin | Connection | Purpose |
|---|---|---|
| Nano A0 | MAX4466 OUT | Microphone ADC input |
| Nano D1/TX | STM32 PA10 | Audio USART data |
| Nano GND | STM32 GND | Common reference |
| STM32 PA2 | ILI9341 DC | Data/command select |
| STM32 PA3 | ILI9341 RST | Display reset |
| STM32 PA4 | ILI9341 CS | Display chip select |
| STM32 PA5 | ILI9341 SCK | Bit-banged serial clock |
| STM32 PA7 | ILI9341 MOSI | Bit-banged display data |
| STM32 PB6 | RC filter input | TIM4_CH1 audio PWM |
| STM32 PA8 | Unused | Reserved as USART1_CK reference |

PA10 is 5 V tolerant on the STM32F103 used here, but confirm the rating for a
different board. Use a level shifter if the board documentation does not
confirm it.

### Filter and amplifier safety

Connect the PWM filter as:

```text
STM32 PB6 -- 2.2 kOhm -- filtered node -- amplifier input
                              |
                            10 nF
                              |
                             GND
```

The filter has `RC = 22 us` and a cutoff near `7.23 kHz`. With the Test 3
firmware, the recorded multimeter averages were approximately 0.41 V, 1.65 V,
and 2.90 V for duty values 32, 128, and 224.

The PAM8403 output is bridge-tied. Connect the speaker directly across `L+`
and `L-` (or `R+` and `R-`); do not connect either speaker wire to ground and do
not place a voltage divider on the amplifier output. A voltage divider belongs
at the amplifier input. The 8 ohm, 0.5 W speaker can be damaged by sustained
maximum amplifier power, so begin at minimum volume and increase gradually.

## USART frame format

The transmitter groups 32 samples into one 35-byte binary frame:

| Offset | Length | Contents |
|---:|---:|---|
| 0 | 1 | `0xAA` sync marker |
| 1 | 1 | Sequence number, wraps 255 to 0 |
| 2..33 | 32 | Audio samples, 8 bits each |
| 34 | 1 | XOR of bytes 1..33 |

The receiver does not assume that every `0xAA` is a frame boundary, because
`0xAA` can also be a sample value. It hunts for a marker, collects the next 34
bytes, validates the XOR, then copies the samples to the ring buffer. A failed
checksum is discarded and counted; there is no retransmission because delayed
audio is worse than one missing sample.

The display counters mean:

```text
Frames OK       checksum-valid frames accepted
Seq gaps        valid frames whose sequence was not the expected next value
Checksum        frames rejected by the XOR check
ORE/FE/NE       STM32 overrun, framing, and noise errors
```

## Firmware files

| File | Use |
|---|---|
| [`main.c`](main.c) | Complete final STM32 audio application |
| [`arduino_mic.ino`](arduino_mic.ino) | Complete final Arduino transmitter |
| [`test_guides/code/01_clock_display_stm32.c`](test_guides/code/01_clock_display_stm32.c) | Test 1 replacement |
| [`test_guides/code/02_usart_sawtooth_stm32.c`](test_guides/code/02_usart_sawtooth_stm32.c) | Test 2 replacement |
| [`test_guides/code/03_pwm_rc_filter_stm32.c`](test_guides/code/03_pwm_rc_filter_stm32.c) | Test 3 replacement |
| [`test_guides/code/04_microphone_capture.ino`](test_guides/code/04_microphone_capture.ino) | Test 4 Arduino capture |
| [`test_guides/code/05_audio_pipeline_stm32.c`](test_guides/code/05_audio_pipeline_stm32.c) | Numbered Test 5 replacement |
| [`test_guides/code/05_audio_tx.ino`](test_guides/code/05_audio_tx.ino) | Standalone Test 5 transmitter |

Each STM32 test file is a complete replacement source. It includes its own
`main()`, initialization, display routines, interrupt handlers, and
`Error_Handler()`. It requires the existing CubeIDE-generated `main.h`, HAL
library, startup files, and linker script. Compile only one application source
containing `main()` at a time.

## Quick build and test guide

### Before flashing

1. Confirm the STM32 project builds with its generated `main.h` and HAL files.
2. Confirm the ILI9341 wiring and shared Arduino/STM32 ground.
3. Keep the PAM8403 disconnected until the PWM and filter test passes.
4. Back up the project's current `main.c` before every STM32 replacement.

### Numbered tests

Use the detailed procedures in the [test guide index](test_guides/00_TEST_GUIDES_INDEX.md).
The short sequence is:

1. [Clock and display](test_guides/01_clock_display.md): flash the complete
   Test 1 source and confirm the ILI9341 works at 72 MHz.
2. [USART sawtooth](test_guides/02_usart_sawtooth.md): upload the binary
   sawtooth sketch and confirm contiguous bytes at 250000 baud.
3. [PWM and RC filter](test_guides/03_pwm_rc_filter.md): use PB6 duty values
   32, 128, and 224; verify the filtered averages with a multimeter or LED.
4. [Microphone capture](test_guides/04_microphone_capture.md): adjust the
   MAX4466 until speech avoids sustained 0 and 255 ADC clipping.
5. [Framed audio](test_guides/05_audio_pipeline.md): upload
   `arduino_mic.ino`, flash the complete `main.c`, and connect the amplifier
   through its input attenuator.
6. [Long-run drift](test_guides/06_long_run_drift.md): run for at least 60
   seconds and watch for pops or ORE.
7. [Error injection](test_guides/07_error_injection.md): introduce one
   temporary fault at a time and observe the matching counter.

For each STM32 test, use this replacement workflow:

```text
back up current main.c
copy the complete numbered STM32 source into main.c
build and flash
verify the pass condition
restore the backup or replace main.c with the next numbered source
```

### Final application

For the demonstrable final state:

1. Upload [`arduino_mic.ino`](arduino_mic.ino) to the Nano.
2. Copy [`main.c`](main.c) over the CubeIDE application source and build/flash.
3. Start the PAM8403 volume at minimum.
4. Confirm the PB6/RC node and amplifier wiring.
5. Speak into the MAX4466 and increase volume only as far as the speaker can
   handle cleanly.

## Verified results

The current hardware journey recorded these results:

| Test | Result |
|---|---|
| Clock/display | Passed at HSE x9 = 72 MHz |
| USART sawtooth | Passed after changing polling to interrupts |
| PWM/filter | Passed with 2.2 kOhm + 10 nF, multimeter and LED checks |
| Microphone ADC | Passed at approximately 16.03 kHz after gain adjustment |
| Framed audio | Speech audible and demonstrable, but quiet/noisy |

A representative final display was:

```text
Frames OK = 132572
Seq gaps  = 1
Checksum  = 0
ORE FE NE = 0/0/0
```

The single sequence gap is consistent with the Nano already transmitting when
the STM32 reset. It is not evidence of a continuing loss when the counter stays
stable afterward.

## Quick troubleshooting

| Symptom | First checks |
|---|---|
| Blank display | 3.3 V/GND, CS/DC/RST/SCK/MOSI, HSE present, `HAL_Delay()`, orientation `0xC8` |
| No good frames | TX-to-PA10 direction, common ground, 250000 baud, 72 MHz clock |
| Errors rise during screen updates | Use the interrupt-driven source; do not restore polling |
| ORE increases | USART IRQ priority 0, TIM2 priority 1, read `SR` before `DR` |
| Checksum/sequence errors | Correct frame source, clean wiring, stable ground, no wrong baud |
| Frames valid but no sound | Return to Test 3, verify PB6, RC node, PAM8403 input, and speaker |
| Speech clips at 0/255 | Reduce MAX4466 gain |
| Speech is quiet and knob adds noise | Increase amplifier input level carefully; keep the documented input attenuator and volume low |
| Arduino linker error `__vector_19` | Use the register-level transmitter; do not combine `Serial` with a custom UDRE ISR |

## Detailed documentation

- [USART-focused guide index](guides/00_index.md)
- [Clocking and baud-rate details](guides/03_clocking_and_baud_rates.md)
- [Protocol details](guides/04_usart_protocol.md)
- [STM32 interrupt receiver](guides/06_stm32_receiver_and_interrupts.md)
- [Audio and filter details](guides/07_audio_playback_and_filter.md)
- [Complete bring-up procedure](guides/08_bringup_and_test_sequence.md)
- [Debugging history](TestJourney.md)
- [Original design reference](AUDIO_USART_PLAN.md)

The project is intentionally left in its demonstrable state. The detailed
guides record optional future improvements separately from the verified USART
implementation.
