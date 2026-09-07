# USART Protocol

The link uses asynchronous USART1/USART0 at `250000` baud with `8N1`: eight
data bits, no parity bit, and one stop bit. The payload is binary, not text.

## Frame layout

Every frame is exactly 35 bytes:

| Byte offset | Length | Meaning |
|---:|---:|---|
| 0 | 1 | `0xAA` sync marker |
| 1 | 1 | Sequence number, wrapping from 255 to 0 |
| 2..33 | 32 | Eight-bit audio samples |
| 34 | 1 | XOR of bytes 1 through 33 |

The sync marker is not included in the checksum. The checksum covers the
sequence byte and every sample:

```text
checksum = sequence XOR sample[0] XOR sample[1] ... XOR sample[31]
```

The Arduino computes this value before placing the frame in its transmit ring.
The STM32 recomputes it after collecting the 34 bytes following `0xAA`.

## Why a sync byte is not enough

`0xAA` is a valid eight-bit audio value. It can occur in the sequence, sample,
or checksum positions. A receiver that simply splits on every `0xAA` will
occasionally start in the middle of a frame and produce permanent misalignment.

The STM32 parser therefore has two states:

1. **Hunt:** ignore bytes until `0xAA` arrives.
2. **Collect:** store the next 34 bytes, validate the XOR, then accept or
   discard the frame.

After a checksum failure the parser returns to hunt mode. The next marker can
be found even if the previous frame was damaged.

## Sequence checking

The current source initializes `expected_seq` to zero. Therefore the first
checksum-valid frame is compared with zero just like every later frame; it does
not establish a special baseline. If the Arduino was already transmitting when
the STM32 left reset, that first frame can legitimately have another sequence
number and increment `seq_gap` once. The receiver then sets
`expected_seq = received_sequence + 1` and continues checking from there.

Treat the startup value as a baseline when judging a long run. A gap that
continues to increase after startup means a frame was lost, rejected, or
received out of order; a single initial gap is not evidence of continuing
transport failure.

## Error counters

The final display exposes the following counters:

| Counter | Meaning |
|---|---|
| `frames_ok` | Complete frames whose XOR checksum passed |
| `seq_gap` | Valid frame sequence did not match the expected next value |
| `csum_err` | Collected frame failed the XOR checksum |
| `ore_cnt` | STM32 USART overrun error |
| `fe_cnt` | STM32 framing error, usually a baud/line-level problem |
| `ne_cnt` | STM32 noise error |

These counters separate transport faults from analog faults. For example,
`frames_ok` increasing with all error counters at zero proves the USART path,
but does not by itself prove that the speaker or amplifier is wired correctly.

## Ring-buffer handoff

After validation, the STM32 copies the 32 samples into a 512-byte circular
buffer. The receive interrupt owns `ring_head`; the playback interrupt owns
`ring_tail`. The buffer count is calculated modulo 512:

```text
fill = (head + 512 - tail) % 512
```

At 16 kHz, 512 samples represent 32 ms of audio. That is enough to absorb
short interrupt delays and small clock-rate differences without making the
latency large.

## Why no retransmission

This is a real-time demonstration, not a file-transfer protocol. Waiting for an
acknowledgement or retransmitting a damaged frame would arrive after the audio
deadline. The design instead discards bad data, counts it, and keeps playing
with the buffer contents already available.

## Binary monitor warning

The sawtooth and audio transmitters intentionally write raw bytes. An Arduino
Serial Monitor will show replacement characters or apparently random symbols.
That is expected. Use the STM32 display counters, a logic analyzer, or a serial
terminal configured for a binary view when inspecting the transport.
