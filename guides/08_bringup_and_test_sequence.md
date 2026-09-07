# Bring-Up and Test Sequence

The numbered tests isolate one failure domain at a time. Keep the amplifier
and speaker disconnected until the PWM and filter have been checked.

## Shared wiring rules

```text
Arduino Nano D1/TX -> STM32 PA10/USART1_RX
Arduino GND        <-> STM32 GND
```

The display remains on the established pins: PA2/DC, PA3/RST, PA4/CS,
PA5/SCK, and PA7/MOSI. Audio PWM is PB6/TIM4_CH1. PA8 remains unused.

## Replacement procedure for every STM32 test

1. Back up the current project `main.c`.
2. Copy the complete numbered STM32 source into `main.c`.
3. Build and flash the STM32 project.
4. Check the pass condition below.
5. Restore the backup or replace `main.c` with the next numbered source.

The sources are independent applications. Do not import the current `main.c`
from a test file, and do not compile two files containing `main()` together.

## Test 1: clock and display

Use [the complete Test 1 source](../test_guides/code/01_clock_display_stm32.c).
Keep the Arduino disconnected. The STM32 should select HSE x9 = 72 MHz,
initialize the ILI9341, fill the screen, and display the title. Leave it running
for about one minute to ensure the reset timing is stable.

Pass means the display is reliable at 72 MHz. A blank screen points first to
the HSE, display wiring, orientation byte `0xC8`, or a remaining busy-loop
delay.

## Test 2: USART sawtooth

Upload [the sawtooth Arduino sketch](../test_guides/code/02_usart_sawtooth.ino)
and use [the complete STM32 receiver](../test_guides/code/02_usart_sawtooth_stm32.c).
Connect TX and common ground. The receiver locks to the first byte, then checks
the incrementing `0..255` pattern.

Pass means `GOOD BYTES` increases and `ERROR BYTES` stays at zero for at least
30 seconds. Raw binary can look like gibberish in a text Serial Monitor; the
display counters are the test result.

## Test 3: PWM and RC filter

Use [the complete PWM source](../test_guides/code/03_pwm_rc_filter_stm32.c).
Connect PB6 through 2.2 kOhm to the test node and place 10 nF from that node to
ground. The firmware cycles duty values 32, 128, and 224 once per second.

With no oscilloscope, use a DC multimeter at the filtered node. The recorded
values matched approximately 0.41 V, 1.65 V, and 2.90 V. A 2.2 kOhm series
resistor and LED to ground should also show three visibly different brightness
levels. Do not connect the PAM8403 until the node is within 0-3.3 V and follows
the duty order.

## Test 4: microphone capture

Upload [the complete capture sketch](../test_guides/code/04_microphone_capture.ino)
with the MAX4466 connected to 5 V, ground, and A0. Open the Serial Monitor at
115200 baud. Silence should be near 128; speech should widen the range.

Pass means the count increases by about 4,000 samples per 250 ms and normal
speech avoids sustained 0 or 255 clipping. The working adjustment produced
approximately `peak=190`, `trough=61`.

## Test 5: final framed audio

Upload [the complete final Arduino transmitter](../arduino_mic.ino), then use
[the complete final STM32 source](../main.c) or the identical
[numbered Test 5 source](../test_guides/code/05_audio_pipeline_stm32.c).

Start the PAM8403 at minimum volume. Verify the PB6/RC node first, then connect
the amplifier input through the documented 10 kOhm series and 2.2 kOhm shunt
attenuator. The display should show increasing `Frames OK` and zero checksum
and hardware errors. Speech is expected to be recognizable but may be quiet.

The recorded run reached:

```text
Frames OK = 132572
Seq gaps  = 1
Checksum  = 0
ORE FE NE = 0/0/0
```

The single startup sequence gap is consistent with the transmitter already
being mid-stream when the receiver reset.

## Test 6: long-run drift

Reuse the complete Test 5 sources. Let the link run for a few seconds first so
the receiver's startup sequence alignment has settled, then record the
counters. Speak and remain silent for at least 60 seconds, repeat with
continuous speech, and record them again. There should be no repeatable pop,
`ore_cnt` and `fe_cnt` should have no new increments, and `csum_err` should have
no new increments. `seq_gap` should likewise remain at its startup baseline (a
single initial gap is possible when the Nano was already transmitting). A stable
ring fill is evidence that the HSE clock and adaptive hold/skip policy are doing
their job.

## Test 7: error injection

Reuse Test 5 and make one temporary change at a time:

| Injection | Expected observation |
|---|---|
| Set `UBRR0` to the 9600 expression while STM32 stays at 250000 | Framing errors and/or checksum failures |
| Briefly disturb the RX connection | Noise, framing, checksum, or sequence counter changes |
| Temporarily disable interrupts in the main loop for longer than 40 us | `ore_cnt` increases |
| Flip `frame[34]` after checksum calculation | `csum_err` increases |

Restore the normal source immediately after each demonstration. A fault counter
that changes and then stops when the fault is removed confirms the corresponding
diagnostic path.

For the overrun injection, use this temporary block in the STM32 main loop:

```c
__disable_irq();
for (volatile uint32_t i = 0; i < 6000; i++) { __NOP(); }
__enable_irq();
```

At 250000 baud, one byte arrives every 40 us. The blackout is deliberately
longer than that interval. A delay inside `TIM2_IRQHandler()` is not sufficient
on this firmware because USART1 has higher NVIC priority and preempts TIM2.
Remove the blackout immediately after the demonstration.

## Recovery checklist

When a test fails, return to the last passing layer:

1. Blank display: rerun Test 1 and check ILI9341 power and GPIO wiring.
2. Sawtooth errors: check TX/RX direction, common ground, 72 MHz clock, and
   exact 250000 baud.
3. Good frames but no sound: rerun Test 3, then isolate the amplifier and
   speaker path.
4. ORE: confirm USART priority 0, TIM2 priority 1, and status-before-data
   handling.
5. Repeated pops: confirm HSE clock, ring size, and adaptive playback logic.
