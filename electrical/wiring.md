# Wiring

## Board: TenStar Robot ESP32-C6 Super Mini (26 × 18 mm)

| GPIO | Use | Notes |
|---|---|---|
| 8 | Onboard WS2812 | Diagnostic status LED. Always shows connection and race state, even if a strip fails. |
| 9 | BOOT button | Hold for 3 s at runtime to forget the Wi-Fi credentials. |
| 12 / 13 | USB D− / D+ | Native USB (CDC). Don't use these pins. |
| 20 | Strip 1 data | Default value, changeable on the settings page. |
| 19 | Strip 2 data | Default value (not yet confirmed on the real wiring), changeable on the settings page. |
| 24+ | SPI flash | Don't use these pins. |
| *TBD* | Battery sense (ADC) | Planned. See *Battery monitoring* below. |

Strip pins can be any GPIO from 0 to 23 except 8, 9, 12 and 13. The two strips must use different pins. Each strip can be inverted (reversed in direction) on the settings page.

## Power path (planned)

```
18650 ─ DW01A + 8205A protection board ─ slide switch ─┬─ BAT pads (onboard linear charger + 3V3 regulator)
                                                        ├─ strip 1 +V / strip 2 +V
                                                        └─ voltage divider → ADC pin
```

- The strips run straight from the cell side, not from the 3V3 pin.
- As far as anyone has confirmed, the board has no over-discharge cutoff, so treat it as unprotected. The protection board goes inline in the wiring, not wrapped around the cell.
- Strip brightness is deliberately kept low in firmware (`STRIP_BRIGHTNESS = 64`).

## LED strips

- There are 2 strips, each with 5 pixels, cut from 60/m IP65 strip (84 × 10 × 2.7 mm, 5 mm chips).
- They are wired with silicone wire, soldered directly. v1 has no connectors.
- There are no series resistors, pull-downs or capacitors, which keeps the wiring simple on purpose. The firmware drives each data pin low after every send, so a released pin never floats.

## Battery monitoring (not built yet)

A resistor divider from the cell + to an ADC-capable GPIO (GPIO0 to GPIO6 on the C6) will let the firmware warn about, and shut down at, low cell voltage. Choose resistor values that keep a full cell (4.2 V) under the ADC's useful range of about 2.5 V, for example 100 k / 100 k.

## Known issues

- On battery, Wi-Fi was unreliable at full TX power, probably because the 3V3 regulator sags during transmit bursts. The firmware now sets 8.5 dBm. If brownouts come back, add a few hundred µF across 3V3/GND. The settings page shows uptime and the last reset reason, so you can diagnose this without USB.
