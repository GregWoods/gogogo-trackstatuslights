# Mk2 considerations

Lessons from building mk1 (the current three-piece design: two light pods plus a battery/electronics box), and some possible directions for mk2.

## Problems with mk1

- **Repairs are hard.** Wires are threaded through holes and then soldered in place, so nothing can be taken apart without desoldering.
- **The ESP32 board isn't held securely.** Plugging in the USB cable pushed the board out of its clip. It can't be reached now without desoldering the light pods and taking the whole unit apart.
- **The strips only fit one way round in the pods.** The soldered end of each strip takes up more room, so a strip can't be flipped. The pods need to fit the strips either way round.
- **Use circuit boards for the light pods.** A PCB in each pod would let SIL header pins be soldered straight on, so no more wires. The pins would need very careful placement to line up with their mating sockets in the battery box.

## Possible approaches

### 1. One-piece light pods and electronics box

- The two light pods are joined by a flat plate thick enough to run the wires through.
- The Thingiverse riser steps that raise the bridge would need one extra step to make up for the plate's height.
- The battery/electronics box goes in from below, through a large rectangular hole in the floor of the bridge's top walkway. It then needs its own lid.
- Instead of cutting a hole in the walkway floor, it might be easier to jigsaw out most of the yellow plastic under the tyre arch, which also removes a large chunk of floor. The removed section could be 3D printed as one piece with the light pods.

### 2. Two parts: a pod tray plus a separate box with one connector

- As in approach 1, the two pods are joined, but by a tray that hangs under the bridge. That reduces the clearance underneath.
- The tray connects to the battery/electronics box with a single connector, through a smaller hole in the walkway.
- Ideally the connector is fixed to a PCB or to the print itself, for example a 3-pin 0.1" pitch SIL male/female pair. Failing that, any small 3-way connector on flying leads would do.
- An open-top battery box with a removable lid would make the long wires and the connector easier to tuck away.

### 3. Keep the three-piece design, but with an open-top battery box and lid

- The lid gives access for maintenance.
- It removes the need for a USB-C cable port.
- It allows the battery to be removed and leaves room for future modifications.

### 4. Drop the Scalextric gantry

- Either design a new gantry from scratch, or use a laser-cut wooden one from Magnetic Racing.

## Related

- Current wiring: [../electrical/wiring.md](../electrical/wiring.md)
- Current enclosure: [../hardware/enclosure/](../hardware/enclosure/)
