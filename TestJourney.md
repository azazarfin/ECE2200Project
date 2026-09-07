# STM32 Audio USART Test Journey

This file records the hardware bring-up sequence, observed symptoms, root causes, and fixes. It is intended to prevent repeated debugging of the same problems.

## Current Status

| Test | Status | Evidence / result |
|---|---|---|
| 1. Clock and display | Passed | ILI9341 initialized and displayed text after switching to 72 MHz HSE/PLL. |
| 2. USART sawtooth | Passed after fixes | Display showed more than 3 million good bytes. The first run had one startup alignment error; the receiver now locks to the first byte. |
| 3. PWM and RC filter | Passed | Multimeter readings matched the expected average voltages for duty values 32, 128, and 224. |
| 4. Microphone capture | Passed after gain adjustment | Timer sampling is approximately 16 kHz, silence is centered near 128, and speech reaches about 190/61 without clipping. |
| 5. Framed audio | Speech audible but too quiet | USART framing is healthy, the analog path works, and speech is recognizable, but volume is low and raising the PAM8403 pot increases noise. Optimize gain staging next. |

## Test 1: Clock and ILI9341

### Goal

Run the STM32F103 from the 8 MHz HSE crystal through PLL x9 at 72 MHz, while keeping the ILI9341 reset and power-on delays correct.

### Problem found

The original code used a calibrated busy-loop delay. After changing the CPU clock from 8 MHz to 72 MHz, those delays became approximately nine times too short. The display could fail to initialize or appear blank.

### Fix

- Added HSE + PLL x9 clock configuration.
- Replaced the busy-loop delay with `HAL_Delay()`.
- Kept the existing bit-banged ILI9341 driver and font table.

### Result

Test 1 passed on the hardware. The display initialized and rendered text.

### Replacement file

[`test_guides/code/01_clock_display_stm32.c`](test_guides/code/01_clock_display_stm32.c)

## Test 2: USART Sawtooth

### Goal

Send a continuous binary sequence from the Arduino at 250000 baud and verify that the STM32 receives contiguous values.

### Arduino Serial Monitor symptom

The Serial Monitor showed symbols and replacement characters. This is expected because the sketch sends raw binary bytes with:

```cpp
Serial.write(value++);
```

The monitor is not a text protocol viewer for this test. The STM32 display counters are the meaningful result.

### Problem 1: blank or missing display output

The first standalone sawtooth receiver focused only on USART reception and did not keep the complete ILI9341 display behavior. A test replacement must still initialize the display if the display is part of the pass criterion.

### Fix 1

The sawtooth replacement now includes the complete ILI9341 driver, screen initialization, and live `GOOD BYTES` / `ERROR BYTES` counters.

### Problem 2: display was upside down

The ILI9341 `MADCTL` register was initialized with `0x08`, which selected the wrong orientation for the physical panel mounting. The display worked, but the text was rotated 180 degrees.

### Fix 2

Changed the orientation data byte to:

```c
ILI9341_WriteData(0xC8);
```

`0xC8` preserves the BGR setting and flips both axes for the observed panel orientation.

### Problem 3: `ERROR BYTES` increased quickly

The receiver originally polled USART from the main loop. Bit-banged ILI9341 drawing is slow compared with the 40 us byte interval at 250000 baud. While the display was being updated, bytes could arrive faster than the polling loop serviced them.

### Fix 3

The receiver is now interrupt-driven:

- `USART_CR1_RXNEIE` enables the receive interrupt.
- `USART1_IRQHandler()` reads the status register before the data register.
- The main loop only updates the display counters.

This keeps display drawing out of the byte reception path.

### Problem 4: one startup error

The Arduino may already be part-way through the `0..255` sequence when the STM32 finishes reset. If the STM32 assumes the first byte must be zero, it reports a false initial mismatch.

### Fix 4

The receiver now locks onto the first received byte and expects the following byte in the sequence. Real missing or corrupted bytes still increment `ERROR BYTES`.

### Observed result

The hardware photo showed:

- `GOOD BYTES` increasing to more than 3 million.
- `ERROR BYTES` equal to 1 before the startup-lock fix.
- A readable, working display after the orientation fix.

After flashing the updated receiver, the expected result is a continuously increasing `GOOD BYTES` counter and stable `ERROR BYTES = 0`.

### Replacement files

- Arduino: [`test_guides/code/02_usart_sawtooth.ino`](test_guides/code/02_usart_sawtooth.ino)
- STM32: [`test_guides/code/02_usart_sawtooth_stm32.c`](test_guides/code/02_usart_sawtooth_stm32.c)

## Test 3: PWM and RC Filter

### Goal

Verify that PB6/TIM4_CH1 produces a 281.25 kHz PWM carrier and that the installed 2.2 kohm + 10 nF filter produces a usable analog level.

### Procedure

1. Back up the current project `main.c`.
2. Copy [`test_guides/code/03_pwm_rc_filter_stm32.c`](test_guides/code/03_pwm_rc_filter_stm32.c) over `main.c`.
3. Build and flash.
4. Probe PB6 directly, then probe the filtered node after the resistor.
5. Do not connect the PAM8403 until the waveform and voltage range are verified.

### No-oscilloscope alternative

If an oscilloscope is unavailable, set a multimeter to DC volts and measure from the filtered RC node to STM32 GND. As the display cycles through `32`, `128`, and `224`, expect approximately `0.41 V`, `1.65 V`, and `2.90 V` respectively for a 3.3 V supply. The exact carrier edges cannot be observed with a multimeter, but the timer configuration establishes the 281.25 kHz carrier in firmware. Do not connect the PAM8403 until the filtered voltage changes in the correct order and remains within 0-3.3 V.

### Expected behavior

The display shows the current duty value while the firmware cycles through `32`, `128`, and `224`. The filtered voltage should move with the duty cycle.

### Result

Test 3 passed using the no-oscilloscope multimeter procedure. The measured filtered-node voltages matched the expected values for all three displayed duty settings:

| Duty | Expected average | Hardware result |
|---:|---:|---|
| `32 / 255` | approximately 0.41 V | Matched |
| `128 / 255` | approximately 1.65 V | Matched |
| `224 / 255` | approximately 2.90 V | Matched |

This confirms that TIM4_CH1 is driving PB6, the duty-cycle register changes are taking effect, and the installed 2.2 kohm + 10 nF RC node produces the expected average voltage. Its 22 us RC time constant is the same as 1 kohm + 22 nF, so the cutoff remains approximately 7.23 kHz. The exact carrier waveform was not directly observed because no oscilloscope was available.

An additional LED test also passed. PB6 was connected through a 2.2 kohm resistor to an LED, with the LED cathode to ground. The brightness changed with the displayed duty values, independently confirming that PB6 is toggling and that TIM4_CH1 duty updates are reaching the pin.

## Test 4: Microphone ADC

### Goal

Verify MAX4466 power, ground, output wiring, and Arduino ADC behavior independently of the STM32 audio path.

### Wiring

```text
MAX4466 VCC -> Arduino 5V
MAX4466 GND -> Arduino GND
MAX4466 OUT -> Arduino A0
```

### Expected behavior

Silence should produce a relatively narrow ADC range around the microphone bias point. Speech or clapping should widen the range. Persistent 0 or 255 readings indicate wiring, power, or gain problems.

### Observed result

The reported sample count increased by approximately 4,013 samples every 250 ms, confirming an effective sample rate of approximately 16.05 kHz. During quiet conditions, values such as `peak=135` and `trough=102` remained centered near the 8-bit midpoint of 128, so power, ground, A0 wiring, ADC configuration, and Timer2 sampling are working.

During speech, the output reached 255 and 0. This is analog clipping from excessive MAX4466 gain, not a USART or STM32 failure. Reduce the MAX4466 trimpot gain until normal speech stays below 255 and above 0; a useful target is `peak 190-235` and `trough 40-90`.

### Result after gain adjustment

Test 4 passed. The sample count increased by 4,007 samples every 250 ms, confirming an effective sample rate of approximately 16.03 kHz. Silence stayed tightly centered near 128, with typical readings such as `peak=129` and `trough=125`. Speech reached approximately `peak=190` and `trough=61`, giving a strong signal without touching the 0 or 255 clipping limits.

The first output line previously showed `0 peak=0 trough=255` because the main loop printed immediately before the first 250 ms sampling window completed. The sketch now waits one reporting interval before entering the main loop. The preceding garbled characters occur when the Serial Monitor is opened at the previous 250000-baud setting; set it to 115200 for this test.

### Replacement file

[`test_guides/code/04_microphone_capture.ino`](test_guides/code/04_microphone_capture.ino)

## Test 5: Framed Audio Pipeline

### Goal

Run microphone capture, framed USART transport, STM32 parsing, ring-buffer playback, PWM, and filtered audio output.

### Replacement files

- Arduino: [`arduino_mic.ino`](arduino_mic.ino)
- STM32: [`test_guides/code/05_audio_pipeline_stm32.c`](test_guides/code/05_audio_pipeline_stm32.c) or the identical root [`main.c`](main.c)

### Required order

1. Back up the current project `main.c`.
2. Replace it with the complete final audio source.
3. Upload `arduino_mic.ino` to the Nano.
4. Start the PAM8403 volume at minimum.
5. Verify PB6 and the RC-filtered node before connecting the amplifier input.
6. Connect the amplifier through a 10 kohm series resistor and 2.2 kohm shunt-to-ground attenuator at its input.

### Expected display counters

```text
Frames OK    increasing
Seq gaps     0
Checksum     0
ORE FE NE    0/0/0
```

### Observed link result

The final pipeline reached `Frames OK = 132572`, `Seq gaps = 1`, `Checksum = 0`, and `ORE FE NE = 0/0/0`. The frame counter increased continuously for several minutes. This proves that Arduino sampling, USART transmission, STM32 reception, checksum validation, sequence tracking, and frame parsing are working. The single sequence gap is consistent with a startup/reset alignment event and is not enough to explain complete silence. The remaining fault is downstream of the parser: TIM4/TIM2 playback, PB6 wiring, the RC filter, input attenuator, PAM8403, or speaker.

### Downstream isolation procedure

1. Return the STM32 to the Test 3 PWM replacement source.
2. Keep the existing RC filter, attenuator, PAM8403, and speaker connected.
3. Set the PAM8403 volume slightly above minimum.
4. Watch for a soft click or thump each second as the duty cycles through `32`, `128`, and `224`.
5. If clicks are absent, test the speaker and PAM8403 separately.
6. If clicks are present, return to the final audio source and slowly increase volume; the downstream analog path is proven.

The LED test confirmed PB6 PWM output. Combined with the earlier matching RC multimeter readings, PB6 and the RC filter are working. If audio remains silent with the final firmware, focus on the attenuator wiring, PAM8403 power/output wiring, or speaker.

### Downstream click result

With the RC filter, input attenuator, PAM8403, and speaker connected, Test 3 produced an audible click once per second as the duty changed. This confirms the complete downstream analog path is working. The remaining Test 5 check is to return to the final framed-audio firmware, speak into the microphone, and slowly increase the PAM8403 volume until speech is clear.

### Volume optimization

Speech is now audible but too quiet, and increasing the PAM8403 volume also increases noise. This indicates that the signal entering the amplifier is too small relative to the amplifier’s noise floor. Optimize gain in this order:

1. Replace the `10 kOhm` series attenuator resistor with `2.2 kOhm`, keeping the `2.2 kOhm` shunt to ground. This raises the amplifier input from roughly 15-18% to about 33% of the filtered PWM signal.
2. If more loudness is still needed, add a software gain of about `1.5x` around the 128 midpoint on the STM32 before writing `TIM4->CCR1`.
3. Increase the MAX4466 trimpot slightly until speech peaks approach about `220` and troughs approach about `40`, without clipping at 0 or 255.
4. Power the PAM8403 from a separate clean 5 V supply if possible, and add `100 uF` bulk plus `0.1 uF` ceramic decoupling directly across its supply pins.
5. If the volume is still insufficient, use a more efficient speaker or a 4 Ohm 3 W speaker; the current 8 Ohm 0.5 W speaker may be the limiting factor.

### Build issue: duplicate `__vector_19`

The first Test 5 Arduino build failed with `multiple definition of __vector_19`. The sketch defined `ISR(USART_UDRE_vect)`, but Arduino Nano's `HardwareSerial0.cpp` also defines that vector whenever the sketch references `Serial`. Calling `Serial.begin(250000)` therefore linked the core implementation and caused the duplicate.

The transmitter now initializes USART0 directly for 250000 baud, 8 data bits, no parity, and one stop bit. It no longer references the `Serial` object, so `HardwareSerial0.cpp` is not linked and the sketch's UDRE interrupt is the only definition.

### Amplifier safety

Do not put a voltage divider between the PAM8403 and speaker. The PAM8403 output is bridge-tied, so the speaker must connect directly across the two output terminals and neither speaker wire should connect to ground. Because the PAM8403 can deliver more power than the 0.5 W speaker rating, do not assume that 100% volume is safe. Use a 10 kohm series resistor and 2.2 kohm shunt resistor at the amplifier input for about 18% attenuation, then keep the volume knob low and increase it gradually.

## Debugging Checklist

When a later test fails, isolate the layer before changing firmware:

1. **Blank display:** confirm display power, shared ground, CS/DC/RST/SCK/MOSI wiring, and run Test 1 again.
2. **Upside-down text:** confirm `ILI9341_WriteData(0xC8)` in `ILI9341_Init()`.
3. **Gibberish Serial Monitor:** determine whether the sender is transmitting binary. Sawtooth and audio frames are binary by design.
4. **No good bytes:** check Arduino TX -> STM32 PA10, shared ground, 250000 baud, 72 MHz clock, and the correct replacement `main.c`.
5. **Errors increase during display updates:** use the interrupt-driven receiver; do not return to a polling loop.
6. **One initial sequence error:** use the startup-lock logic in the updated sawtooth source.
7. **USART overrun (`ORE`):** verify the USART IRQ priority is higher than the playback timer and that the USART handler reads `SR` before `DR`.
8. **Audio pops after seconds:** run the HSE clock and adaptive ring-buffer logic; do not use the old 8 MHz HSI timing.
9. **Amplifier noise or clipping:** disconnect the amplifier, verify the PWM/RC node first, reduce gain, and keep the PAM8403 volume low during bring-up.

## Important Build Rule

Only one application source containing `main()` may be compiled at a time. Use the numbered replacement file as the project `main.c`; do not compile the old `stm32.c` and the new `main.c` together if both contain `main()`.

The complete design reference remains [`AUDIO_USART_PLAN.md`](AUDIO_USART_PLAN.md), and the step-by-step files remain in [`test_guides/`](test_guides/00_TEST_GUIDES_INDEX.md).
