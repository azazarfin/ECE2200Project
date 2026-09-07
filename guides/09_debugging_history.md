# Debugging History

This is the short version of the journey recorded in
[`TestJourney.md`](../TestJourney.md). It explains why the current code looks
different from the original sensor application.

## 1. Clock change made the display blank

The original application used the reset HSI behavior and a hand-calibrated
busy-loop delay. Switching to HSE x9 made the processor nine times faster, so
the ILI9341 reset and wake-up delays became too short. The display could appear
dead even though the clock itself was correct.

**Fix:** configure HSE 8 MHz through PLL x9, then use `HAL_Delay()` for all
display timing. Test 1 passed after this paired change.

## 2. Display orientation was wrong

The panel initialized, but the original `MADCTL` data `0x08` did not match the
physical mounting orientation. Text appeared upside down.

**Fix:** use `0xC8`, preserving BGR while reversing both display axes for the
installed panel.

## 3. Polling lost bytes at 250000 baud

At 8N1, a byte arrives every 40 us. The bit-banged ILI9341 drawing routines can
take longer than that. A main-loop polling receiver therefore missed bytes
while refreshing the display.

**Fix:** enable the USART1 RX interrupt and move byte capture into
`USART1_IRQHandler()`. Display updates remain in the main loop. The sawtooth
test then produced millions of good bytes.

## 4. The first sawtooth error was a reset artifact

The Arduino transmitter does not stop when the STM32 resets. If the receiver
expects the first byte after reset to be zero, it reports a false mismatch when
the stream is already part-way through 0..255.

**Fix:** lock to the first received byte and validate only subsequent bytes.

## 5. The old zero sentinel could not carry audio

The sensor receiver used a helper that returned `0` when no byte was ready.
Audio sample zero is valid, so a caller using `if (c)` would throw away genuine
silence and corrupt every following frame.

**Fix:** remove that polling API from the audio path and process the byte only
when RXNE is asserted by the interrupt.

## 6. A custom Arduino UDRE ISR caused a linker error

The first transmitter used both `Serial.begin()` and a custom
`ISR(USART_UDRE_vect)`. Arduino's `HardwareSerial0.cpp` supplied another
definition of the same vector, producing:

```text
multiple definition of __vector_19
```

**Fix:** configure USART0 registers directly and avoid the Arduino `Serial`
object in the final binary transmitter. The custom UDRE interrupt is then the
only owner of that vector.

## 7. Raw audio initially clipped

The MAX4466 gain was high enough that speech drove the eight-bit ADC output to
0 and 255. Those readings were analog clipping, not a serial framing failure.

**Fix:** reduce the microphone trimmer. The working measurements were centered
near 128 during silence and reached approximately 190/61 during speech.

## 8. PWM was verified without an oscilloscope

Test 3 used the installed 2.2 kOhm resistor and 10 nF ceramic capacitor. The
multimeter readings for duty values 32, 128, and 224 matched the expected
0.41 V, 1.65 V, and 2.90 V averages. An LED also changed brightness correctly.

**Conclusion:** PB6/TIM4_CH1 and the RC average are working. The exact carrier
edges were not directly observed because no oscilloscope was available.

## 9. Final link is healthy but audio is quiet

The final display reached 132572 valid frames, one sequence gap, zero checksum
errors, and zero ORE/FE/NE errors. Speech is audible but low, and raising the
PAM8403 control raises noise as well.

**Interpretation:** the primary remaining limitation is analog gain staging,
not USART delivery. The documented optional analog change is a smaller series
resistor at the amplifier input; a modest software gain, cleaner supply, or a
more efficient speaker are later options.

## 10. Safety clarification

The PAM8403 is bridge-tied. The speaker connects directly across `L+`/`L-` or
`R+`/`R-`; neither lead is grounded. A voltage divider belongs at the amplifier
input, never across the amplifier output. The 8 ohm, 0.5 W speaker should not be
driven continuously at the amplifier's maximum setting.
