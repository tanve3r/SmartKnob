# Prototype (proof of concept)

Prove every part works on a large board before ordering the small final PCBs.

**Follow [STEP_BY_STEP.md](STEP_BY_STEP.md)** for what to order, flash and test, in order.

> **Untested hardware.** The boards pass KiCad's checks and the firmware builds, but nothing has been manufactured or powered.

![Block diagram](../docs/images/prototype/block-diagram.png)

## Which boards do you need?

| Your fan | Order |
|---|---|
| BLDC with a remote (Atomberg and similar) | **Motherboard only.** The fan keeps full mains on its normal wiring and is controlled by infrared. No relay module, capacitors or mains board |
| Ordinary (induction) fan | Motherboard and the mains board (TRIAC, using parts you own). A relay module can check the capacitor-step logic, **with no mains on it** |

| | Motherboard | Mains board |
|---|---|---|
| Size | 160 × 110 mm | 110 × 85 mm |
| Voltage | 3.3 V and 5 V only | **230 V** |
| Gerbers | [motherboard-gerbers.zip](motherboard/fab/motherboard-gerbers.zip) | [mains-test-gerbers.zip](mains-test/fab/mains-test-gerbers.zip) |
| Schematic | [PDF](motherboard/motherboard-schematic.pdf) | [PDF](mains-test/mains-test-schematic.pdf) |
| Parts list | [CSV](motherboard/fab/motherboard-bom.csv) | [CSV](mains-test/fab/mains-test-bom.csv) |
| Top / bottom | [top](../docs/images/prototype/motherboard-top.png) · [bottom](../docs/images/prototype/motherboard-bottom.png) | [top](../docs/images/prototype/mains-board-top.png) · [bottom](../docs/images/prototype/mains-board-bottom.png) |

Order settings: 2 layers, 1.6 mm FR-4, 1 oz copper, HASL. All parts are through-hole. What you own and what to buy is in [INVENTORY.md](INVENTORY.md).

## Before you order: check your modules

Pin order differs between sellers. Print [motherboard-fit-check-1to1.pdf](motherboard/motherboard-fit-check-1to1.pdf) (and the [mains board sheet](mains-test/mains-test-fit-check-1to1.pdf)) at **100 % scale**, lay your modules and parts on it, and compare:

| Socket | The board expects (left to right) | If yours differs |
|---|---|---|
| OLED A / OLED B | GND VCC SCL SDA / VCC GND SCL SDA | Use whichever socket matches |
| BME280 | GND 3V3 SDA SCL | Use the JST cable connector next to it |
| DS3231 | 32K SQW SCL SDA VCC GND | Use the JST connector |
| SCD41 | VCC GND SCL SDA | Use the JST connector |
| DS18B20, IR transmitter | S V G (V in the middle) | If G V S, turn the module round |

**Never plug a module into a socket whose labels don't match it.** Also measure your PBF-4 fuse holder: the mains board takes a 20 or 22.5 mm pin pitch.

## Assembly

1. Solder resistors, then sockets and connectors, then the larger parts.
2. DevKitC-1: two 22-pin female strips; antenna end towards the top edge.
3. Mains board: bend the H11AA1 and MOC3023 legs out to 10.16 mm, and the outer TRIAC legs out to 5.08 mm.

## Firmware (ESP-IDF 6.0)

In [firmware](firmware):

```
idf.py build flash monitor
```

Use the DevKitC-1's **UART** USB port. On your machine the ESP-IDF environment is `C:\Espressif\tools\Microsoft.v6.0.PowerShell_profile.ps1`.

After that first USB flash, [SmartKnob Studio](../app/README.md), the laptop app, connects over Bluetooth, sets up Wi-Fi, edits schedules and updates the firmware over the air.

![Firmware layers](../docs/images/prototype/firmware-layers.png)

| Folder (under `app_modules`) | What lives there |
|---|---|
| `config` | Pin map |
| `device_drivers` | One folder per part: BME280, SCD41, DS3231, DS18B20, OLED, knob, LEDs, relays, TRIAC, IR |
| `device_abstraction` | Room readings, fan output (relays/TRIAC or infrared), input, screen |
| `application` | Fan controller (manual, auto, schedule, CO2 alarm), app commands, smart mode screen, test screens, menu |
| `infrastructure` | Saved settings, Bluetooth, Wi-Fi, web upload, firmware update, clock |

The speed, auto-mode, schedule and CO2 rules come from the same tested `knobcore` library the final product uses. The BME280 driver is Bosch's, the screen font is Adafruit's and the JSON parser is cJSON (licences in `third_party`).

**Controls:** turn the knob to move, press to select, BTN to go back. Before the knob is soldered, use the DevKitC **BOOT** button (short = next, long = select/back) or type `n`, `p`, `e`, `b` in the serial monitor.

## Test order

| Menu item | Pass when |
|---|---|
| 6 I2C scan | 3c, 76 or 77, 68, and 62 (with the SCD41) appear |
| 5 Sensors | Believable temperature, humidity, CO2 and time |
| 7 LEDs + buzzer, 8 Knob | Each LED lights, the buzzer beeps, turns and presses count |
| 2 Fan type → *IR remote*, then 4 IR remote | Learn Power and Speed 1–4 from the fan's remote, then each sends |
| 3 Fan speed | BLDC fan follows the speed; for ordinary fans, relays click in order |
| 1 Smart mode | In auto, speed follows temperature; breathe near the SCD41 and the CO2 warning appears |
| 10 Wi-Fi + BLE | Shows the Bluetooth and Wi-Fi state; set both up from the [app](../app/README.md) |
| 9 TRIAC (mains board) | About 100 zero crossings per second; the lamp dims |

The knob keeps running the chosen mode (manual, auto or schedule) on every screen. The fan, TRIAC and LED tests take over while open; leaving the fan or TRIAC test resets the output before the knob takes control again.

This tests the hardware and control rules. The final product runs its own ESP-IDF firmware: [firmware/dial](../firmware/dial) for the M5Stack Dial and [firmware/room_pod](../firmware/room_pod) for the room pod ([setup](../docs/SETUP.md)). SmartKnob Studio works with both. Code the two projects share is in [firmware/components](../firmware/components).

## Mains board safety

- 230 V can kill. Have someone qualified check it, and mount it in an insulating box with nylon screws before connecting mains.
- Start with a 40 W filament lamp, then one fan of 100 W or less. TRIAC speed control usually makes a fan hum; that is why the final design uses capacitor steps.
- Fit jumper **JP1** only when the motherboard is powered from the mains board, **never while USB is connected**. Without USB there is no 5 V, so the buzzer and relay module won't work.
- Keep USB unplugged the first few times mains is on, and never touch the board while it is powered.
