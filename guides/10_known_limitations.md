# Known Limitations

This page distinguishes what has been verified from what remains imperfect.

## Verified in the current demonstration

- The STM32 display initializes with the HSE x9, 72 MHz clock configuration.
- `HAL_Delay()` keeps the ILI9341 reset timing valid after the clock change.
- The Arduino-to-STM32 sawtooth link works at 250000 baud with interrupt-driven
  reception.
- PB6/TIM4_CH1 duty changes are visible with the 2.2 kOhm/10 nF filter and with
  a 2.2 kOhm LED test resistor.
- The Arduino microphone stage samples at approximately 16.03 kHz after gain
  adjustment.
- The framed audio link has produced valid frames with zero checksum and UART
  hardware errors in the recorded run.
- Speech reaches the speaker and is demonstrable.

## Current limitations

### Audio loudness and noise

Speech is quieter than desired. Raising the PAM8403 volume raises noise because
the amplifier is being driven from a small filtered signal. The current
10 kOhm/2.2 kOhm input attenuator intentionally trades loudness for safer gain
staging.

### No direct oscilloscope measurement

The 281.25 kHz PB6 carrier was established from the timer clock and confirmed
indirectly with the multimeter average and LED brightness. A scope or logic
analyzer would still be required to inspect edge shape, ripple, and exact
carrier frequency directly.

### Independent sample clocks

Arduino and STM32 each generate 16 kHz from a separate oscillator. The ring
buffer and adaptive hold/skip logic manage the difference, but they do not make
the clocks phase-locked. A rare repeated or skipped sample is preferable to a
buffer overrun and may be inaudible.

### XOR checksum strength

The one-byte XOR catches many single-bit and odd-error patterns, but it is not a
cryptographic or strong burst-error code. It is intentionally small and easy to
explain in an ECE 2200 USART demonstration.

### No retransmission

Bad frames are counted and discarded. Retransmission would add latency and is
not appropriate for this real-time audio path.

### Startup sequence alignment

The transmitter can be mid-frame when the STM32 resets. The parser hunts for a
valid marker and checksum, so the first accepted sequence may not be zero. A
single startup `seq_gap` is therefore possible; a steadily increasing count is
not expected during a healthy run.

### Binary diagnostics

The final Arduino transmitter intentionally has no human-readable serial log.
Text monitoring belongs to the separate Test 4 capture sketch. The STM32
display is the primary live diagnostic for the binary stream.

## Optional future improvements

These are not required to preserve the demonstrated state:

1. Replace the amplifier-input 10 kOhm series resistor with 2.2 kOhm to raise
   signal level while retaining the 2.2 kOhm shunt.
2. Apply a modest digital gain around the 128 midpoint, with saturation limits.
3. Add clean PAM8403 supply decoupling, such as 100 uF plus 0.1 uF near the
   module.
4. Use a speaker with a rating and efficiency better matched to the amplifier.
5. Use a stronger checksum or CRC if the link is later used outside the course
   demonstration.
6. Add a synchronized clock or a sample-rate feedback protocol on hardware that
   supports it. The STM32F103 synchronous USART mode is not suitable here
   because the required external-clock slave direction is unavailable.

## Important boundary

Do not combine these optional improvements with a test that is intended to
reproduce the recorded result. First return to the known working source and
hardware, then change one layer at a time and record the new measurements in
`TestJourney.md`.
