# GoGoGo track status lights

F1-style start lights for the Scalextric Dunlop bridge. Two 5-LED bars, one on each side of the bridge, are driven by an ESP32-C6 running off an 18650 cell. The lights follow the race state that [lapcounter-server](../lapcounter-server) publishes over MQTT.

| Folder | What's in it |
|---|---|
| `firmware/` | Arduino sketches. `mqtt_lights/` is the production firmware. |
| `firmware/libraries/` | Code shared between sketches (the Improv Wi-Fi protocol). |
| `firmware/bringup/` | Small test sketches used while bringing up the board. |
| `electrical/` | Wiring, pin map and parts list. |
| `hardware/enclosure/` | OpenSCAD sources for the light bars and control box, plus the design history (`prompts.md`). |
| `docs/` | How the lights talk to the lap counter (`mqtt.md`), and lessons and ideas for the next version (`mk2.md`). |

## Build and flash

```sh
cd firmware
arduino-cli compile --upload -p COM5 \
  --fqbn esp32:esp32:esp32c6:CDCOnBoot=cdc \
  --libraries libraries mqtt_lights
```

`CDCOnBoot=cdc` is required: the board uses the C6's native USB, so without it Serial and Improv never reach the PC. `--libraries libraries` lets the sketch find the shared Improv code. If the upload fails, check the port with `arduino-cli board list`.

To set up Wi-Fi, or move the lights to a different network, use https://www.improv-wifi.com in Chrome or Edge, over USB. There is no need to reset the board first: the new network replaces the saved one. Once the board is connected, its settings page is at http://trackstatuslights.local/.

## Enclosure

The `.scad` files here are the master copies. Render STL files to `hardware/enclosure/out/` (git-ignored), or straight to the 3D-print folder on the NAS:
`Z:\greg\3D Design and Print\3D Print Models (mine)\neopixel-start-lights`. That folder holds print output only: STL and gcode.
