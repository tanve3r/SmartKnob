# Install and safety

**230 V mains can kill. If you are not trained to work on mains wiring, hand this document and the board to a qualified electrician.** This design has not been built, tested or certified. In India, a home-made mains device has no BIS approval, which can matter for insurance.

## Will it fit?

Measure before you order.

| Item | Size |
|---|---|
| M5Stack Dial | 51 × 51 × 32 mm (overlaps a 45 mm 2-module opening by about 3 mm each side) |
| Fan driver in its box | 75 × 61 × 28 mm |
| Capacitor block | about 40 × 25 × 20 mm (check yours) |

The driver box and capacitor need their own space behind the plate. A 2-module or 3-module back box is too small. Use a large box with free space (typically 6 modules or more, depending on depth), or add a second box next to the switch box. Check the Dial's [structure files](https://github.com/m5stack/M5_Hardware/tree/master/Products/K130_Dial/Structures) before cutting your plate; this project does not include a faceplate adapter.

**Wi-Fi:** a metal back box can block the Dial's radio. Test Wi-Fi and the pod link with everything held in place before closing the wall. A PVC box avoids the problem.

## BLDC fans with their own remote (Atomberg and similar)

These need **no speed control**. Remove the old regulator and give the fan full mains; the room pod controls it by infrared, or the knob by Wi-Fi for Atomberg smart models.

The knob still needs power. Either use a USB charger, or build the fan driver as a power supply only: fit **J1, F1, RV1, PS1, C1 and J3**, leave out the relays and everything on the capacitor side, and wire the fan directly to the supply instead of J1 "FAN".

## Wiring (ordinary fans)

```
 MCB / wall switch ── L ──► J1 "L"
 Neutral ───────────── N ──► J1 "N" ─── (fan neutral stays on the supply neutral)
 Fan live wire ◄──────────── J1 "FAN"

 Capacitor block:  2.2 µF lead ► J2 "A"   3.3 µF lead ► J2 "B"   common ► J2 "COM"

 J3 "+12V" / "GND" ──► Dial rear power terminal (check its + and − marking)

 J4  ◄── Dial PORT.A      pin1 GND(black)  pin2 leave open(red)  pin3 G13(yellow)  pin4 G15(white)
 J5  ◄── Dial PORT.B      pin1 GND(black)  pin2 leave open(red)  pin3 G2(yellow)   pin4 G1(white)
```

- Remove the old regulator completely. Never put it in series with this board.
- One ceiling fan only, 100 W maximum. No lights, sockets or other loads.
- Capacitor wire colours differ between brands. Use the values printed on the block.
- Keep low-voltage wires (J3, J4, J5) physically apart from mains wires. Sleeve them and tie them down so a loose mains strand cannot touch them.
- Solder or glue the jumper wires at J4 and J5 so they cannot work loose.

## Bring-up, in this order

**1. Unpowered checks**
- Look for solder bridges, especially around J1, J2, the relays and PS1.
- With a multimeter, each pin of J1 and J2 to each pin of J3, J4 and J5 must read open. An insulation tester (500 V) should read above 100 MΩ.
- No short between J1 L and N.

**2. Low-voltage test, no mains connected**
- Feed 12 V from a bench supply (300 mA limit) into J3 and connect the Dial.
- Set the knob to "Normal fan". Check continuity with the meter:

| Speed | J1 L connects to |
|---|---|
| Off | nothing |
| 1 | J2 A (through 10 Ω) |
| 2 | J2 B (through 10 Ω) |
| 3 | J2 A and J2 B |
| 4 | J1 FAN |

Changing speed should produce a click, about 1.5 s of pause, then another click. Starting from off into speed 1 or 2 first runs at full power for 2 s.

**3. Mains test**
- Board closed in its box. Use a supply protected by a 30 mA RCD/RCCB. Stand clear; do not probe the live board.
- Start with a 40 W incandescent lamp in place of the fan **for speed 4 and off only**, then the real fan with its capacitor block.
- Run for an hour, switch off at the MCB, then check for heat, smell or discolouration.

**Never connect a USB cable to the Dial while the board is connected to mains.** Update over Wi-Fi (OTA), or isolate the mains first.

## Built-in protections and their limits

| Protection | What it does |
|---|---|
| 1 A fuse, varistor | Fault current and surges |
| Certified isolated supply | Separates the knob from mains |
| 6.4 mm minimum mains-to-low-voltage spacing | Enforced by KiCad design rules |
| Bleed resistors, 10 Ω surge resistors | Discharge capacitors, protect relay contacts |
| Break-before-make relay sequencing | Never switches one charged capacitor onto another |

Not included: over-temperature cut-off, fan current sensing, or welded-relay detection. The wall switch or MCB remains your means of isolation. After power-off, wait 10 s before touching the capacitor terminals.
