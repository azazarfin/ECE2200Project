# Test 6: 60-Second Drift and Overrun Test

## Objective

Catch the independent-clock drift and USART overrun failures that can be missed during a short demonstration.

## Required firmware checks

Start from the complete repository-root [`../main.c`](../main.c) application and [`../arduino_mic.ino`](../arduino_mic.ino) transmitter. Replace the whole existing CubeIDE `main.c`; this test does not need another firmware variant.

- HSE x9 clock configuration from Test 1
- `USART1_IRQHandler()` reads `SR` before `DR` and counts ORE/FE/NE
- USART IRQ priority is 0; TIM2 playback IRQ priority is 1
- TIM2 uses the adaptive ring-buffer logic from Test 5
- Main-loop display updates are approximately 1 Hz and never run in an ISR

## Procedure

1. Start the complete pipeline with the PAM8403 volume low.
2. Speak, then remain silent, for at least 60 seconds.
3. Let the link run for a few seconds so startup alignment has settled. Record
   `frames_ok`, `seq_gap`, `csum_err`, `ore_cnt`, and `fe_cnt` as the baseline,
   then record them again at the end.
4. Repeat once with continuous speech and once with silence.

## Pass/fail

**Pass:** no periodic pop, no new `ORE` or framing errors, no new checksum
errors, and no new sequence gaps after the startup baseline. The absolute
`seq_gap` value may be one (or another small value) if the transmitter was
already mid-stream when the receiver reset. A small adaptive sample skip/repeat
is expected to prevent buffer exhaustion and should not be audible. **Fail:** a
pop at a repeatable interval indicates clock drift or a ring-buffer policy
error; a rising ORE count indicates an interrupt-priority or ISR-latency
problem.
