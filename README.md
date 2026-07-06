# EV1527 Decoder V3.2

Firmware for an FT61EC2X microcontroller that learns and recognizes a single
EV1527-protocol RF remote code.

## Behavior

- `LEARN_BTN` not held, no code learned yet -> LED off, idle.
- `LEARN_BTN` held -> LED steady on (learn-mode indicator).
- `LEARN_BTN` held and the first confirmed RF frame arrives -> that code is
  stored as the learned code; the LED blinks whenever this code is detected
  again while still in learn mode.
- `LEARN_BTN` released, code already learned -> LED off by default; it turns
  on during learn mode and flashes whenever the learned code is detected.

## Hardware

| Signal      | Pin           |
| ----------- | ------------- |
| RF receiver | `PORTA.PA6`   |
| Learn button| `PORTC.PC4`   |
| LED         | `PORTC.PC3`   |

## Build

Source is `EV1527_decoder_V3.2.C`, targeting the FT61EC2X device (see
`EV1527_decoder_V3.2.prj`).
