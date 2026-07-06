# EV1527 Decoder V3.2

Firmware for an FT61EC2X microcontroller that decodes a single EV1527-protocol
RF remote code and can be taught to recognize one specific remote.

## RF decoding (interrupt handler)

`PA6` is watched via a pin-change interrupt. A free-running Timer1 tick count
is captured on every edge to measure the duration since the previous edge:

- **Falling edge** — the elapsed time is the preceding HIGH pulse width,
  saved as `lastHighDuration`.
- **Rising edge** — the elapsed time is the preceding LOW gap width, and is
  classified as one of:
  - `SYNC_MIN_TICKS`–`SYNC_MAX_TICKS` -> the EV1527 sync gap; starts a new
    24-bit frame (`bitIndex` reset to 0).
  - greater than `SYNC_MAX_TICKS` -> signal considered lost; aborts any
    in-progress frame and invalidates the pending candidate code.
  - otherwise, while a frame is in progress -> a data bit, decoded as
    `1` if `lastHighDuration > elapsed` (this LOW gap), else `0` — a
    high-time-vs-low-time PWM ratio, not an absolute threshold.

Bits shift MSB-first into a 3-byte (24-bit) `frameCode` buffer.

## Repeat confirmation

A freshly completed 24-bit frame is held as a `candidateCode`, not trusted
immediately. Only when the *next* completed frame exactly matches the
previous candidate does the firmware treat it as a confirmed code
(`frameReady`). One corrupted repeat is enough to reset confirmation and
require two fresh matching frames.

## Main loop behavior

- **`LEARN_BTN` held (learn mode):** LED is steady on.
  - No code learned yet: the first confirmed frame becomes the learned code;
    the LED blinks once to acknowledge it, then returns to steady on.
  - Code already learned: a confirmed frame matching the learned code blinks
    the LED once, then returns to steady on. A confirmed frame that does
    *not* match is silently ignored — it does not overwrite the learned code.
- **`LEARN_BTN` released (normal mode):** LED is off by default. Any
  confirmed frame is discarded without comparison — matching against the
  learned code and flashing on recognition is not implemented in this branch
  of the current firmware, so the LED never lights during normal operation
  regardless of which remote is heard.

## Hardware

| Signal       | Pin         |
| ------------ | ----------- |
| RF receiver  | `PORTA.PA6` |
| Learn button | `PORTC.PC4` |
| LED          | `PORTC.PC3` |

## Build

Source is `EV1527_decoder_V3.2.C`, targeting the FT61EC2X device (see
`EV1527_decoder_V3.2.prj`).
