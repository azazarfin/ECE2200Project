# Test 7: USART Error Injection

## Objective

Demonstrate that the link reports errors visibly instead of hiding them inside audio.

Start from the complete repository-root [`../main.c`](../main.c) application and [`../arduino_mic.ino`](../arduino_mic.ino) transmitter, then apply only the temporary fault shown for each test.

## Counters to show on the ILI9341

```text
Frames OK    <frames_ok>
Seq gaps     <seq_gap>
Checksum err <csum_err>
ORE / FE / NE <ore_cnt>/<fe_cnt>/<ne_cnt>
```

Update these values from the main loop only. The display driver is bit-banged and must remain out of interrupt handlers.

## Tests

### 1. Baud mismatch

The final transmitter configures USART0 registers directly; it does not use a
`Serial` object. Temporarily change only this line in `arduino_mic.ino` (or the
standalone Test 5 transmitter):

```cpp
UBRR0 = (F_CPU / 16UL / 9600UL) - 1UL;
```

Leave the STM32 at 250000 baud. Do not add `Serial.begin()` while the custom
UDRE interrupt is present, because the Arduino core can then define the same
USART interrupt vector twice. The STM32 `fe_cnt` should increase, or frames
should fail checksum validation. Restore the 250000 expression afterward.

### 2. Ground/signal integrity

With power off, inspect the shared ground. During a controlled test, briefly disturb the RX connection. Expect `fe_cnt`, `ne_cnt`, `csum_err`, or `seq_gap` to change. Restore the connection immediately; do not leave the input floating.

### 3. Forced overrun

For a short, controlled test only, add this temporary blackout in the STM32
`main()` loop (for example immediately after a statistics refresh):

```c
__disable_irq();
for (volatile uint32_t i = 0; i < 6000; i++) { __NOP(); }
__enable_irq();
```

At 72 MHz this holds global interrupts for roughly 80 us, longer than the
40-us byte interval at 250000 baud, so at least one receive byte can be
overwritten and `ore_cnt` should increment. A TIM2 delay alone is not a
reliable injection because USART1 has higher NVIC priority and preempts TIM2.
Remove the blackout immediately after the demonstration.

### 4. Checksum corruption

In the Arduino transmitter, flip one sample after computing it:

```cpp
frame[10] ^= 0x01; /* temporary fault injection */
```

If the corruption happens before the checksum is calculated, it remains a valid frame. To test checksum rejection, flip `frame[34]` after the checksum loop instead. `csum_err` must increase.

## Pass/fail

**Pass:** each injected fault changes the expected counter and normal operation resumes when the fault is removed. **Fail:** no counter change means the IRQ status read, parser state machine, or display statistic update is incomplete.
