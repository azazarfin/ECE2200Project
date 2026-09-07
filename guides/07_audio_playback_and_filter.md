# Audio Playback and Filter

The digital transport ends at an eight-bit sample value. The STM32 turns that
value into a high-frequency PWM duty cycle, then the analog network and
amplifier turn the filtered voltage into sound.

## PWM reconstruction

TIM4 channel 1 drives PB6 with:

```text
timer clock = 72 MHz
PSC = 0
ARR = 255
carrier = 72,000,000 / 256 = 281.25 kHz
```

For each 16 kHz playback tick, TIM2 writes the current sample to `CCR1`.
Sample 0 produces approximately 0% duty, 128 produces approximately half
duty, and 255 produces approximately full duty. The PWM average therefore
follows the audio waveform around the 128 midpoint.

## Installed RC filter

The working hardware uses:

```text
PB6 -- 2.2 kOhm -- filtered node
                         |
                       10 nF ceramic
                         |
                        GND
```

Its time constant is:

```text
RC = 2,200 * 10 nF = 22 us
```

The first-order cutoff is:

```text
fc = 1 / (2 * pi * RC) ~= 7.23 kHz
```

This is the same time constant as 1 kOhm plus 22 nF. The 281.25 kHz carrier
is far above the cutoff, while the speech band remains usable.

## No-oscilloscope verification

The exact PWM edges cannot be seen on a multimeter, but the average filtered
voltage can be checked safely. With the Test 3 firmware cycling through
`32`, `128`, and `224`, the expected values for a 3.3 V supply are roughly:

| Duty | Expected filtered average |
|---:|---:|
| 32/255 | 0.41 V |
| 128/255 | 1.65 V |
| 224/255 | 2.90 V |

Those values matched the recorded hardware measurements. An LED through a
2.2 kOhm resistor also changed brightness with the three duty settings,
confirming that PB6 toggles even without an oscilloscope.

## PAM8403 input connection

The current documented attenuator is placed at the amplifier input, after the
RC node:

```text
filtered node -- 10 kOhm series -- PAM8403 input
                         |
                       2.2 kOhm
                         |
                        GND
```

This is approximately 18% of the filter-node voltage. The demonstration works
with this arrangement, but speech is quiet and increasing the amplifier knob
also raises noise. That is a gain-staging limitation, not evidence that USART
frames are bad.

The optional next adjustment is to replace the 10 kOhm series resistor with
2.2 kOhm while retaining the 2.2 kOhm shunt. This gives more amplifier input
level. It is an analog experiment and is not required for the current
demonstration.

## Speaker safety

The PAM8403 output is bridge-tied (BTL). Connect the speaker directly across
one output pair, such as `L+` and `L-`. Do not connect either speaker lead to
ground, and do not put a voltage divider or capacitor intended for a
single-ended amplifier between the PAM8403 output and the speaker.

The existing speaker is rated about 8 ohm, 0.5 W, while a PAM8403 can deliver
more power than that. Turning the volume knob to 100% can overheat or damage
the speaker. Start at minimum, increase only until the sound is clear, and
watch for audible distortion or excessive cone movement.

## Gain and noise observations

The MAX4466 gain was reduced until normal speech stayed away from ADC rails.
The recorded speech range was approximately 190 peak and 61 trough. Increasing
the MAX4466 gain further risks clipping; increasing the PAM8403 knob amplifies
both signal and noise. Future improvements can include a larger amplifier-input
level, modest digital gain around the 128 midpoint, cleaner 5 V decoupling, or
a more efficient speaker. None is necessary to document the USART result.

## Isolation order

If there is no sound, isolate in this order:

1. Run Test 3 and verify PB6 duty with the LED or multimeter procedure.
2. Verify the filtered node stays between 0 and 3.3 V.
3. Verify the PAM8403 supply and input attenuator wiring.
4. Test the speaker with a known-safe low-level source or the amplifier's
   documented test procedure.
5. Return to the final audio source only after the downstream path clicks or
   responds to the known PWM levels.
