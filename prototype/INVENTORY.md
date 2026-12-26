# Component inventory and shopping list

Compiled from your invoices on 26 December 2026. Quantities are what was invoiced, so count the bags once, especially if you have already used some parts.

## Orders these came from

| Date | Seller | Order / invoice |
|---|---|---|
| 28/08/2025 | Robu.in | 2979726 |
| 07/07/2026 | Amazon (iBAT, Debnath Electronic) | 407-4859192-4559525, 407-4352668-1677961 |
| 07/07/2026 | Sharvi Electronics | ST070726118823 |
| 08/07/2026 | Robu.in | 3567945 |
| 23/07/2026 | Sharvi Electronics | ST220726121091 |
| 23/07/2026 | Robu.in | 3594764 |

## What you own

"Prototype" is how many the two test boards in this folder use (motherboard + mains board).

### Boards and modules

| Item | Have | Prototype | Spare |
|---|---|---|---|
| Espressif ESP32-S3-DevKitC-1-N8R8 | 1 | 1 | 0 |
| 0.96" white OLED, SSD1306 | 1 | 1 | 0 |
| SmartElex BME280 (temperature, humidity, pressure) | 1 | 1 | 0 |
| SmartElex DS3231 clock module (AT24C32) | 1 | 1 | 0 |
| DS18B20 temperature module | 4 | 1 | 3 |
| 38 kHz IR transmitter module | 4 | 1 | 3 |
| TSOP38238 IR receiver | 8 | 1 | 7 |
| 5 V active buzzer | 6 | 1 | 5 |
| Hi-Link HLK-5M03 (230 V to 3.3 V) | 3 | 1 | 2 |

### Mains power parts

| Item | Have | Prototype | Spare |
|---|---|---|---|
| BTA16-600BW TRIAC | 5 | 1 | 4 |
| MOC3023 TRIAC driver | 6 | 1 | 5 |
| H11AA1 zero-cross optocoupler | 5 | 1 | 4 |
| 14D471K varistor | 12 | 1 | 11 |
| 0.1 µF 275 V X2 capacitor | 30 | 2 | 28 |
| 0.01 µF 275 V X2 capacitor | 2 | 0 | 2 |
| PBF-4 fuse holder, 5 × 20 mm | 5 | 1 | 4 |
| 2 A 250 V glass fuse, 5 × 20 mm | 5 | 1 | 4 |

### Resistors

| Value | Have | Prototype | Spare |
|---|---|---|---|
| 220 Ω ¼ W | 18 | 1 | 17 |
| 330 Ω ¼ W | 35 | 5 | 30 |
| 1 kΩ ¼ W | 20 | 2 | 18 |
| 4.7 kΩ ¼ W | 20 | 3 | 17 |
| 10 kΩ ¼ W | 20 | 5 | 15 |
| 220 Ω ½ W | 20 | 1 | 19 |
| 39 Ω 1 W | 20 | 1 | 19 |
| 180 Ω 1 W | 20 | 2 | 18 |
| 33 kΩ 1 W | 20 | 2 | 18 |

### Capacitors and LEDs

| Item | Have | Prototype | Spare |
|---|---|---|---|
| 100 nF 50 V disc | 10 | 3 | 7 |
| 10 µF 100 V electrolytic | 20 | 1 | 19 |
| 470 µF 10 V electrolytic | 20 | 1 | 19 |
| 22 pF 0402 (surface mount) | 10 | 0 | 10 |
| 2.2 µF 0402 (surface mount) | 10 | 0 | 10 |
| LED 5 mm green | 10 | 2 | 8 |
| LED 5 mm orange | 10 | 1 | 9 |
| LED 5 mm red | 10 | 1 | 9 |
| LED 5 mm white | 10 | 1 | 9 |

### Connectors

| Item | Have | Prototype |
|---|---|---|
| Female header strip 1×40 | 4 | about 2 strips, cut up |
| Female header strip 1×20 | 3 | (alternative to the above) |
| Male header strip 1×40 | 5 | part of 1 |
| Screw terminal 3-pin, 5.08 mm (KF301) | 5 | 2 |
| Screw terminal 2-pin, 5.08 mm | 10 | 0 |
| JST-XH socket + cable, 2-pin | 10 | 0 |
| JST-XH socket + cable, 3-pin | 20 | 2 |
| JST-XH socket + cable, 4-pin | 10 | 5 |
| JST-XH socket + cable, 5-pin | 5 | 0 |
| JST-XH socket + cable, 6-pin | 5 | 0 |

### Hardware and other

| Item | Have |
|---|---|
| M3 nylon nuts | 25 |
| M3 × 10 mm female-female nylon spacers | 25 |
| M3 × 10 mm male-female nylon spacers | 25 |
| M3 × 5 mm nylon bolts | 30 |
| 18 × 30 cm single-sided perfboard | 1 |
| Crown gear assortment (58 types) | 1 |

## Buy next

### For the motherboard (buy now)

| # | Item | Qty | Why |
|---|---|---|---|
| 1 | **SCD41 CO2 sensor module** (I²C breakout) | 1 | The only way to test the "open the windows" warning |
| 2 | **EC11 rotary encoder** with push switch (bare 5-pin part or KY-040 module) | 1 | The knob itself |
| 3 | **BC547** NPN transistor | 2 | Drives the buzzer. Do not substitute 2N2222: its pin order differs |
| 4 | **6 × 6 mm tactile push button** | 2 | User button |
| 5 | **4-channel 5 V relay module** that accepts 3.3 V signals | 1 | Ordinary fans only: checks the four-step switching logic with no mains connected. Skip for BLDC fans |
| 6 | 2.54 mm jumper caps | 2 | Power selection link |
| 7 | Female-female Dupont wires | 1 pack | Relay module wiring |
| 8 | Micro-USB **data** cable | 1 | Programming the DevKitC-1, if you don't have one |

**If your proof of concept is only with a BLDC fan (Atomberg and similar):** buy items 1–4 and 8, order only the motherboard, and skip items 9–10.

### For the mains board (buy when the low-voltage tests pass)

| # | Item | Qty | Why |
|---|---|---|---|
| 9 | Insulating plastic enclosure, at least 130 × 100 × 45 mm | 1 | The mains board must not be used bare |
| 10 | 1 A time-lag 5 × 20 mm fuses | 5 | Better protection than the 2 A fuses you have |

### Later, for the small final knob

| # | Item | Qty | Why |
|---|---|---|---|
| 11 | M5Stack Dial (K130) | 1 | The final knob head; the existing knob firmware runs on it |
| 12 | ESP32-C3-DevKitM-1 | 1 | Optional: try the room-pod firmware before ordering its PCB |
| 13 | Fan regulator capacitor block, 2.25 + 3.15 µF (or 2.2 + 3.3 µF), 400 V AC or more | 1 | Ordinary fans only, with the final fan-driver board. **Do not** wire it to the relay module: that has no surge or discharge resistors |

Do **not** buy the parts in the final boards' lists ([ORDERING.md](../docs/ORDERING.md)) yet. Test on these prototype boards first.
