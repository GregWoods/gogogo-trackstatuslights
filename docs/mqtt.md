# MQTT interface

The lights subscribe to the lap counter's Mosquitto broker. By default it is at `10.0.1.10:1883`, with anonymous access. The broker, port, credentials and topic can all be changed on the settings page.

## Topic `race_state` (JSON)

The firmware reads these fields:

- `state`: `NotStarted`, `ArmedForStart`, `Running`, `Yellow`, `Paused`, …
- `start_lights`: a number from 0 to 5
- `yellow_seconds_left`: the first value seen starts a local Dash Window countdown

`race_control` carries commands, not state, and the lights ignore it.

## What the lights show

| Race state | Strips | Onboard LED |
|---|---|---|
| Start sequence | Reds build up with `start_lights` | Red |
| Lights out → Running | Pixels 1 and 5 green (F1 style, no full-green flash) | Green |
| Yellow (Dash Window) | Orange count-up: pixel 1 at 0 s, one more every window/5, all flashing at expiry | Solid orange |
| Paused after yellow / manual pause | All flashing orange | Flashing orange |
| Finished | Chequered white flashing | |

The onboard LED's connection colours: blue = waiting for Wi-Fi credentials, yellow = connecting, green = connected, red = connection failed.

The firmware infers "Paused after yellow", because lapdata doesn't publish `_paused_from_yellow_expiry`.
