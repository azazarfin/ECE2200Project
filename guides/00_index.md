# ECE 2200 Audio USART Guides

This folder explains the working microphone-to-speaker demonstration and the
decisions that led to it. The main topic is the USART link: clock selection,
baud-rate generation, framing, interrupt servicing, error measurement, and the
reason the display remains in the final application.

The firmware is deliberately kept in the state used for the demonstration.
These guides document that state; they do not introduce a new audio design.

## Read in this order

1. [Project transition](01_project_transition.md) explains how the original
   DHT11 display project became the audio project.
2. [System architecture](02_system_architecture.md) maps every signal and
   software layer.
3. [Clocking and baud rates](03_clocking_and_baud_rates.md) derives the clocks,
   USART divisors, timer rates, and throughput budget.
4. [USART protocol](04_usart_protocol.md) explains the 35-byte frame and the
   receiver's parser.
5. [Arduino transmitter](05_arduino_transmitter.md) explains sampling, frame
   creation, and interrupt-driven transmission.
6. [STM32 receiver](06_stm32_receiver_and_interrupts.md) explains the USART
   interrupt, error clearing, buffering, playback timer, and statistics.
7. [Audio playback and filter](07_audio_playback_and_filter.md) explains PWM,
   the installed 2.2 kOhm/10 nF filter, amplifier input attenuation, and
   speaker safety.
8. [Bring-up and test sequence](08_bringup_and_test_sequence.md) gives the
   repeatable hardware procedure.
9. [Debugging history](09_debugging_history.md) records the failures and fixes
   already encountered.
10. [Known limitations](10_known_limitations.md) separates verified behavior
    from remaining limitations and optional future work.

## Complete source files

The numbered test files are complete replacement applications, not fragments:

- [Test source index](../test_guides/00_TEST_GUIDES_INDEX.md)
- [Final STM32 application](../main.c)
- [Final Arduino transmitter](../arduino_mic.ino)

Each STM32 replacement expects only the existing CubeIDE-generated `main.h`,
startup files, linker script, and HAL project. Keep exactly one application
source containing `main()` in the build.

## Evidence and design references

- [Recorded TestJourney](../TestJourney.md) contains the chronological hardware
  results and observations.
- [AUDIO_USART_PLAN](../AUDIO_USART_PLAN.md) is the detailed design reference.
- [Active quick-read README](../README.md) summarizes USART, wiring, timing,
  protocol, tests, and troubleshooting.
- [Original project README](../Old_Readme.md) contains the legacy DHT11 wiring
  and sensor application notes.

## Current demonstrated result

The final link has been observed with:

```text
Frames OK = 132572
Seq gaps  = 1
Checksum  = 0
ORE/FE/NE = 0/0/0
```

Speech is recognizable but the analog output is still quieter and noisier than
an ideal finished product. The USART transport and its counters are the part
that has been most thoroughly verified.
