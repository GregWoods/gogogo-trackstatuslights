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

## Power path (as built)

```
                 DPDT slide switch
18650 + ───────── pole 1 ──┬── ESP32 BAT+ (onboard linear charger + 3V3 regulator)
                           ├── strip 1 +V
                           └── strip 2 +V
18650 − ───────── pole 2 ──┬── ESP32 BAT− / GND
                           ├── strip 1 GND
                           └── strip 2 GND
```

- The switch is DPDT and breaks **both** + and −. Its two output terminals are the star junction: all three outgoing pairs (ESP32 and the two light pods) are soldered directly to them, so the build needs no veroboard or heat-shrunk splices.
- Because the charger sits after the switch, **USB only charges the cell while the switch is on**. With the switch off, USB powers the ESP32 but the cell is isolated.
- The strips run straight from the cell side, not from the 3V3 pin.
- Fit the planned battery divider on the switched side as well, so it doesn't drain the cell while the lights are off.
- A protection PCB sits between the cell and the switch. It is a 30 × 3.8 mm strip board of the kind made for small pouch/prismatic cells, glued to the flat base of the battery holder (see `hardware/enclosure/prompts.md` §13). It gives the over-discharge cutoff the ESP32 board lacks. Its overcurrent trip is probably low (1 to 3 A is typical), but this load is only a few hundred mA.
- The ESP32 board itself has no confirmed over-discharge cutoff, so this protection PCB is what stops the cell being over-discharged.
- Strips run at full brightness (`STRIP_BRIGHTNESS = 255`, on the 0–255 scale). The worst patterns (finish chequer, boot test) draw about 300 mA for both strips, and about 0.6 A peak with Wi-Fi.

## LED strips

- There are 2 strips, each with 5 pixels, cut from 60/m IP65 strip (84 × 10 × 2.7 mm, 5 mm chips).
- They are wired with silicone wire, soldered directly. v1 has no connectors.
- There are no series resistors, pull-downs or capacitors, which keeps the wiring simple on purpose. The firmware drives each data pin low after every send, so a released pin never floats.

## Battery monitoring (not built yet)

A resistor divider from the cell + to an ADC-capable GPIO (GPIO0 to GPIO6 on the C6) will let the firmware warn about, and shut down at, low cell voltage. Choose resistor values that keep a full cell (4.2 V) under the ADC's useful range of about 2.5 V, for example 100 k / 100 k.

## Known issues

- On battery, Wi-Fi was unreliable at full TX power, probably because the 3V3 regulator sags during transmit bursts. The firmware now sets 8.5 dBm. If brownouts come back, add a few hundred µF across 3V3/GND. The settings page shows uptime and the last reset reason, so you can diagnose this without USB.
