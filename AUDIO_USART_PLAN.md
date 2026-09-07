# Real-Time Audio over USART: Mic → Arduino → STM32 → Speaker

> Supersedes `Antigravity_implementation_plan.md`. That draft contained four
> errors (RC filter cutoff, PAM8403 clipping, unhandled USART overrun, and
> unaddressed clock drift) plus two integration bugs found in the existing
> code. All are corrected here.

## 1. Goal & Context

The professor has seen the DHT11 sensor + ILI9341 display demo and asked for a
**microphone → speaker** version. The course objective remains **demonstrating
the USART**.

These two goals pull in different directions, and the plan resolves that
tension explicitly:

| | Sensor demo (current) | Audio alone | This plan |
|---|---|---|---|
| Throughput shown | ~2 B/s | 17.5 kB/s | 17.5 kB/s |
| Link errors visible? | Yes (on screen) | **No** | Yes (on screen) |

> [!IMPORTANT]
> **Audio hides USART errors.** One dropped byte at 16 kHz is 62 µs of sound —
> inaudible. Even ~1% byte loss sounds perfect. So pure audio *removes* the
> visible proof the current demo already has. We therefore **keep the display**
> and repurpose it as a live link-statistics readout, and **add a framed
> protocol** so loss becomes countable. Audio proves sustained throughput; the
> display proves integrity.

## 2. Architecture

```mermaid
graph LR
    MIC["🎤 MAX4466"] -->|"analog → A0"| ARD["Arduino Nano<br>16 kHz ADC<br>frame assembly"]
    ARD -->|"USART1 250000 8N1<br>35-byte frames"| STM["STM32F103 @ 72 MHz<br>parse → ring buffer"]
    STM -->|"PB6 TIM4_CH1<br>281 kHz PWM"| RC["RC filter<br>2.2kΩ + 10nF"]
    RC --> AMP["PAM8403<br>(attenuated)"] --> SPK["🔊 8Ω"]
    STM -.->|"bit-bang SPI"| TFT["ILI9341<br>live USART stats"]
```

## 3. Design Decisions

| Choice | Value | Rationale |
|---|---|---|
| Baud rate | **250000** | Exact integer divisor on *both* MCUs. 115200 has none at 16 MHz (see §3.1). |
| Sample rate | **16 kHz** | 8 kHz audio bandwidth — recognisable voice, not telephone mush. |
| Sample depth | **8-bit** | Matches ADC accuracy at 1 MHz clock; keeps rate affordable. |
| STM32 clock | **HSE ×9 = 72 MHz** | Crystal accuracy (±50 ppm vs ±1%) — required, see §9.2. |
| PWM pin | **PB6 / TIM4_CH1** | PA8 is `USART1_CK`; keep it free (§10). Fallback: PA6/TIM3_CH1. |
| PWM carrier | **281.25 kHz** | 72 MHz / 256. 9× higher than at 8 MHz → far easier to filter. |
| Ring buffer | **512 B** | 32 ms of slack at 16 kHz. |
| Framing | **35 B/frame** | Makes byte loss *countable*. 9% overhead. |
| Display | **Kept** | Preserves visible proof; code already debugged. |

### 3.1 Why 250000 and not 115200

$$
\text{Arduino: } \frac{16\times10^6}{16\times250000}-1 = 3 \;\checkmark
\qquad
\text{STM32: } \frac{72\times10^6}{250000} = 288 = \texttt{0x120} \;\checkmark
$$

Both exact. Compare 115200 on the Arduino (U2X=1):

$$
\texttt{UBRR} = \frac{16\times10^6}{8\times115200}-1 = 16.36 \rightarrow 16
\;\Rightarrow\; 117647\text{ baud } (+2.1\%\text{ error})
$$

Spending 2.1% of a ±5% budget for nothing. *This contrast is itself a demo
slide: both ends must derive the same rate from different crystals.*

### 3.2 Bandwidth budget

$$
\frac{35\text{ B}}{32\text{ samples}}\times 16000 = 17{,}500\text{ B/s}
\quad\text{of}\quad
\frac{250000}{10} = 25{,}000\text{ B/s}
\quad\Rightarrow\quad \mathbf{70\%}
$$

## 4. Bill of Materials

| # | Part | Qty | ~Cost | Note |
|---|---|---|---|---|
| 1 | MAX4466 mic module | 1 | $2.00 | Trimpot gain, **no AGC** |
| 2 | PAM8403 amp **with volume pot** | 1 | $1.50 | Gain is fixed at 24 dB — must attenuate |
| 3 | 8Ω 0.5W speaker | 1 | $0.50 | |
| 4 | 2.2kΩ resistor | 1 | — | RC filter |
| 5 | 10nF ceramic capacitor | 1 | — | RC filter |
| 6 | 10kΩ resistor | 1 | — | Amplifier-input attenuator |
| 7 | 2.2kΩ resistor | 1 | — | Amplifier-input attenuator |

**MAX4466 over MAX9814** — cheaper *and* better here. The MAX9814's AGC winds
gain to maximum during silence, so the room noise floor audibly "pumps"
between words. The MAX4466 trimpot is set once.

## 5. Pin Map

Verified against `stm32.c` — **no conflicts**.

| Pin | Function | Status |
|---|---|---|
| PA2 | ILI9341 DC | existing |
| PA3 | ILI9341 RST | existing |
| PA4 | ILI9341 CS | existing |
| PA5 | ILI9341 SCK | existing |
| PA7 | ILI9341 MOSI | existing |
| PA10 | USART1 RX | existing, rate change only |
| PA8 | *(USART1_CK — left free)* | reserved, §10 |
| **PB6** | **TIM4_CH1 audio PWM** | **new** |

### Wiring

```
MAX4466 VCC → Nano 5V        MAX4466 GND → Nano GND
MAX4466 OUT → Nano A0

Nano TX (D1) → STM32 PA10
Nano GND    ←→ STM32 GND      ← mandatory, see §11

STM32 PB6 ── 2.2kΩ ──┬── 10kΩ ──┬── PAM8403 IN ── Speaker
                    10nF       2.2kΩ
                   │           │
                  GND ─────── GND ── PAM8403 GND ; PAM8403 VCC ── 5V
```

The 10kΩ/2.2kΩ divider attenuates the amplifier input to about 18%
(-14.9 dB), limiting the maximum drive into the PAM8403. Do not put a
divider or series resistor between the PAM8403 output and speaker: the
PAM8403 uses a bridge-tied output and expects the speaker directly across
its output terminals.

## 6. Protocol

```
Byte  0      0xAA        sync
Byte  1      seq         frame counter, wraps 0..255
Bytes 2..33  samples     32 × 8-bit
Byte  34     checksum    XOR of bytes 1..33
```

> [!NOTE]
> **0xAA can occur inside audio data** — a sync byte alone cannot delimit
> frames. The receiver is a state machine that only *accepts* a frame when the
> checksum validates; on failure it discards and hunts for the next 0xAA.
> Sequence continuity then confirms lock. Do not assume sync-byte alignment.

## 7. Arduino — `arduino_mic.ino` (new)

Replaces `arduino_dht11.ino` as the active sketch. `arduino_lm35.ino` stays
untouched as legacy reference.

1. **Setup** — configure USART0 registers directly for 250000 8N1. ADC prescaler /16. Timer2 CTC at 16 kHz.
2. **Timer2 ISR (16 kHz)** — read the ADC result started *last* tick, then
   immediately start the next conversion (zero blocking). Store `result >> 2`
   into the frame buffer.
3. **On 32 samples** — append seq + checksum, push all 35 bytes to a TX ring
   buffer, enable UDRE interrupt.
4. **UDRE ISR** — pop one byte to `UDR0`; disable itself when the ring empties.
5. **Main loop** — empty.

Constants:

$$
\texttt{OCR2A} = \frac{16\times10^6}{8 \times 16000} - 1 = 124
\qquad (\text{CTC, prescaler } 8) \;\;\text{exact}
$$

> [!WARNING]
> **The TX must be interrupt-driven, not one byte per sample tick.** The
> 16 kHz ISR gives 16,000 write opportunities/s but we must send 17,500 B/s.
> Writing one byte per tick is *arithmetically insufficient* and will fall
> behind forever. The UDRE interrupt lets the USART self-pace at full line
> rate, decoupled from the sample clock.

ADC note: /16 prescaler → 1 MHz ADC clock → 13 µs conversion (fits 62.5 µs
easily). This exceeds the 200 kHz spec for full 10-bit accuracy, yielding
roughly 8 effective bits — which is exactly what we keep after `>> 2`. The
speed/accuracy trade is deliberate and lossless for our purposes.

## 8. STM32 — `stm32.c` (modify)

**Additive.** All ILI9341 code, the font table, and `Error_Handler()` are
retained. The plan's earlier "remove ~270 lines" step does **not** happen —
that code is already proven, so keeping it lowers risk.

### 8.1 Add clock configuration

`main()` currently calls `HAL_Init()` and nothing else, so the chip runs on
**HSI 8 MHz** — confirmed by `USART1->BRR = 8000000 / 9600` in
`UART1_Init()`. Add `HAL_RCC_OscConfig` / `HAL_RCC_ClockConfig` for
HSE 8 MHz → PLL ×9 → 72 MHz (APB1 /2, so TIM2/TIM4 still clock at 72 MHz).

### 8.2 Replace the receive path

```c
volatile uint32_t ore_cnt, fe_cnt, seq_gap, csum_err, frames_ok;

void USART1_IRQHandler(void)
{
    uint32_t sr = USART1->SR;

    if (sr & USART_SR_ORE)                { (void)USART1->DR; ore_cnt++; return; }
    if (sr & (USART_SR_FE | USART_SR_NE)) { (void)USART1->DR; fe_cnt++;  return; }
    if (sr & USART_SR_RXNE)               { frame_feed((uint8_t)USART1->DR); }
}
```

Reading `SR` into a local at the top satisfies the required read-order in
every branch. See §9.1 — this is the highest-risk item in the project.

### 8.3 Add timers

| Timer | Config | Purpose |
|---|---|---|
| TIM4 | PSC=0, ARR=255, CH1 PWM on PB6 | 281.25 kHz carrier |
| TIM2 | PSC=0, ARR=4499, update IRQ | 16 kHz sample playback |

$$
\frac{72\times10^6}{256} = 281.25\text{ kHz}
\qquad
\frac{72\times10^6}{16000} = 4500 \Rightarrow \texttt{ARR}=4499
$$

TIM2 ISR pops one sample and writes `TIM4->CCR1`, applying drift correction
(§9.2).

### 8.4 NVIC priorities

| IRQ | Preempt priority |
|---|---|
| USART1 | **0 (highest)** |
| TIM2 | 1 |
| display | main loop only |

The audio ISR tolerates 40 µs of jitter — the ring buffer absorbs it. The
USART tolerates none.

### 8.5 Display: live statistics

Redraw at ~1 Hz **from the main loop only, never from an ISR** — the bit-bang
SPI is slow and must stay preemptible.

```
  USART1 @ 250000  8N1
  ─────────────────────
  Throughput  17.4 kB/s
  Frames OK       4821
  Seq gaps           0
  Checksum err       0
  ORE / FE / NE  0/0/0
```

Keep the existing title and roll-number header. The 5×7 font table already
covers every character needed.

## 9. Critical Pitfalls

Four issues that will each break the demo. §9.3 and §9.4 were found by reading
the existing code and are **not** in the original plan.

### 9.1 🔴 ORE lockup — will kill the demo mid-run

On STM32F1, once `ORE` sets, **the hardware stops shifting in new data until
it is cleared**, and clearing requires reading `SR` *then* `DR` in that order.
The naive handler (test `RXNE`, read `DR`) leaves `ORE` set forever → infinite
interrupt loop, permanently dead receiver.

ST published an application note about a customer hitting exactly this on
**STM32F103, USART RX interrupt, plus a higher-priority timer ISR doing
frequent data collection** — a description of this project. Our timing makes
it near-certain:

- byte arrives every **40 µs**
- TIM2 audio ISR fires every **62.5 µs**
- any preemption past 40 µs sets `ORE`

Fixed by the handler in §8.2 plus the priorities in §8.4.

### 9.2 🔴 Clock drift — pops every few seconds

The Arduino's 16 kHz and the STM32's 16 kHz are independent, so the ring
buffer monotonically fills or empties. On HSI (±1%):

$$
0.01\times16000 = 160\ \text{samples/s}
\quad\Rightarrow\quad
\frac{256}{160} \approx \mathbf{1.6\ s\ to\ overrun}
$$

Two fixes, both free — apply **both**:

1. **HSE crystal** (§8.1). Crystal-vs-crystal ≈ ±100 ppm worst case → 1.6
   samples/s → minutes, not seconds.
2. **Adaptive rate control** in the TIM2 ISR:

```c
uint16_t fill = ring_count();
if      (fill > (RING_SZ*3/4)) { last = ring_pop(); ring_pop(); }  /* run fast */
else if (fill < (RING_SZ/4))   { /* reuse last sample: run slow */ }
else                           { last = ring_pop(); }
TIM4->CCR1 = last;
```

One duplicated or skipped sample is inaudible; a buffer overrun is a loud pop.

### 9.3 🔴 `UART1_ReadByte()` cannot be reused

```c
uint8_t UART1_ReadByte(void) {        // stm32.c:119
  if (USART1->SR & USART_SR_RXNE) return USART1->DR;
  return 0;                           // ← "no data" sentinel
}
```

Callers do `if (c)` to mean "got a byte". That works for ASCII digits, but
**`0x00` is a legitimate audio sample** (minimum amplitude). Polling would
silently discard every silent sample and mangle frame alignment. This function
and its `while(1)` polling loop must be **deleted**, not adapted — replaced by
the interrupt handler in §8.2.

### 9.4 🔴 `delay_ms()` breaks at 72 MHz

```c
void delay_ms(volatile uint32_t ms) {  // stm32.c:128
  for (volatile uint32_t i = 0; i < ms * 1000; i++);
}
```

A calibrated busy-loop. Going 8 MHz → 72 MHz makes every delay **9× shorter**.
`ILI9341_Init()` depends on it for reset and power-on timing (~120 ms), which
would become ~13 ms — **the display would silently fail to initialise, making
it look like the clock change broke everything.**

Fix: replace `delay_ms` with **`HAL_Delay()`**. `HAL_Init()` is already called
and `HAL_RCC_ClockConfig()` updates `SystemCoreClock` and re-inits SysTick, so
`HAL_Delay` stays correct at any clock. Do this **in the same commit** as the
clock change.

## 10. Synchronous mode — document, don't implement

The "S" in USART is synchronous mode. Two hard blockers:

1. The F103's synchronous mode is **master-only** — it drives `CK` and cannot
   accept an external clock. Slave mode only appears on later families
   (G0/L5).
2. Audio flows Arduino → STM32, which would need the STM32 as *slave*.
   Impossible on this part.

`USART1_CK` is on **PA8**, which is why §5 keeps PA8 free rather than putting
PWM there — the constraint can then be demonstrated against real hardware.

The report should make this point, which shows more understanding than working
audio does:

> The drift bug in §9.2 exists *because* the link is asynchronous. A shared
> clock — the "S" in USART — would eliminate it by construction. We cannot use
> it here because the F103 is master-only and our data flows the wrong way.

## 11. Bring-Up Order

Get the professor's request working first (steps 1–4); instrumentation is
strictly additive and cannot break the audio path.

| # | Step | Pass criterion |
|---|---|---|
| 1 | Clock → 72 MHz **+ `HAL_Delay` swap together** (§9.4) | Display still initialises |
| 2 | Arduino sends sawtooth 0→255 at 250000 | STM32 receives contiguous values |
| 3 | TIM4 PWM + RC filter, no amp | Probe PB6: duty tracks data |
| 4 | Mic + amp end-to-end | Voice recognisable, latency < 50 ms, no whine |
| 5 | **Run 60+ s continuously** | No periodic pops; `ORE` stays 0 |
| 6 | Add framing + stats display | No new sequence gaps after startup; checksum errors = 0 |
| 7 | Clap test | Clips cleanly, no random noise |

Step 5 is the drift test — without §9.2 it fails in ~2 s.

## 12. The Demonstration: Error Injection

Pull wires and watch the correct counter increment live. **This is the part
audio cannot do.**

| Action | Flag | Proves |
|---|---|---|
| Temporarily set `UBRR0 = (F_CPU / 16UL / 9600UL) - 1UL`, STM32 stays 250000 | `FE` | Both ends must agree on baud |
| Touch RX line / lift common ground | `NE`, checksum | Signal integrity; why GND is mandatory |
| Temporarily disable interrupts in the STM32 main loop for more than 40 us | `ORE` | Receiver latency budget is real |
| Enable parity, corrupt a bit | `PE` | Detection ≠ correction |

For the baud test, change the register expression in the direct-register
transmitter; do not add `Serial.begin()` alongside its custom UDRE ISR. For the
overrun test, place this block temporarily in the STM32 `main()` loop:

```c
__disable_irq();
for (volatile uint32_t i = 0; i < 6000; i++) { __NOP(); }
__enable_irq();
```

At 72 MHz the blackout is roughly 80 us, while a 250000-baud byte takes 40 us.
Global interrupt masking is intentional here: a delay inside `TIM2_IRQHandler()`
is preempted by the higher-priority USART1 handler and is therefore not a
reliable ORE injection. Remove the block immediately after the demonstration.

## 13. Talking Points

- **Same link, ~9000× the traffic.** Sensor demo: one 4-byte reading every
  2 s (≈2 B/s). Now: 17,500 B/s sustained.
- **Baud accuracy is a clock problem.** 250000 divides exactly from both
  16 MHz and 72 MHz; 115200 divides exactly from neither.
- **Framing converts invisible loss into a number.** Without seq + checksum, a
  dropped byte is 62 µs of silence nobody can hear.
- **Interrupt priority is a design parameter,** not a detail — §8.4 is what
  prevents §9.1.
- **Asynchronous operation is what *causes* the drift problem** (§10).

## 14. File Changes

| File | Action |
|---|---|
| `arduino_mic.ino` | **new** — mic capture, framing, UDRE-driven TX |
| `stm32.c` | **modify** — clock, USART IRQ, TIM2/TIM4, parser, stats; delete `UART1_ReadByte` + `delay_ms`; keep all display code |
| `arduino_dht11.ino` | mark legacy (keep) |
| `arduino_lm35.ino` | untouched |
| `README.md` | update diagram, BOM, wiring, protocol §, display role |
