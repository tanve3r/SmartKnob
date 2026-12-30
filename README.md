# SmartKnob: smart ceiling-fan regulator

A replacement for a 230 V fan regulator. It has a rotary knob with a round display, Wi-Fi and Bluetooth, temperature-based speed control and "open the windows" warnings.

> **Read this before ordering anything**
> - **This is an unbuilt prototype.** The design passes KiCad's checks and the firmware compiles, but no board has been manufactured or powered. Expect to find problems.
> - **The fan driver carries 230 V mains, which can kill.** It is not certified. Have a qualified electrician review and install it. Read [Install and safety](docs/INSTALL_AND_SAFETY.md).
> - **Check the space first.** The fan-driver box is 75 × 61 × 28 mm, plus a capacitor block. It will **not** fit inside a small 2-module switch box. See [Will it fit?](docs/INSTALL_AND_SAFETY.md#will-it-fit)
> - CO2 is used to judge ventilation. It does **not** measure oxygen and does **not** detect carbon monoxide or gas leaks.

## Start with the prototype

Test on the large [prototype boards](prototype/README.md) first, using parts you already own ([inventory](prototype/INVENTORY.md)). The [step-by-step guide](prototype/STEP_BY_STEP.md) says what to order, flash and test. The [laptop app](app/README.md) controls the prototype and the final product, and updates them over the air.

## How it fits together

![Final product block diagram](docs/images/final/block-diagram.png)

![Concept illustration, not to scale](docs/images/final/product-concept.png)

*Concept illustration: the real Dial is 51 mm wide and the pod case 73 × 57 mm.* Printable cases: [render](docs/images/final/enclosures.png). Board images: fan driver [top](docs/images/final/fan-driver-top.png) / [bottom](docs/images/final/fan-driver-bottom.png), room pod [top](docs/images/final/room-pod-top.png) / [bottom](docs/images/final/room-pod-bottom.png). Firmware: [layer diagram](docs/images/final/firmware-layers.png).

The sensors are not in the switch box on purpose: heat and still air there would give wrong temperature and CO2 readings. The infrared LEDs also need to see the fan.

## Which fans work

| Fan | How it is controlled | Knob setting |
|---|---|---|
| Ordinary (induction) ceiling fan | 4 hum-free capacitor steps on the fan driver | Normal fan |
| BLDC or other fan with an IR remote | Fan gets full power; the pod replays your remote's keys | IR remote |
| Fan with a 433 MHz fixed-code remote | Same, with optional radio modules on the pod | 433 MHz remote |
| Atomberg smart (Wi-Fi) models | Local network commands, no cloud | Atomberg Wi-Fi |
| Rolling-code, 2.4 GHz or Bluetooth remotes | **Not supported** | – |

## Features

- Turn to set speed, press to switch between manual and auto, hold for the menu.
- **Auto mode** raises or lowers fan speed around your target temperature. A fan makes you feel cooler; it cannot lower the room's actual temperature.
- **Ventilation warnings:** yellow from 1000 ppm CO2; a flashing "OPEN THE WINDOWS" screen and beeps from 1400 ppm; more urgent from 2000 ppm.
- Web page, Bluetooth, Home Assistant (MQTT), over-the-air updates.
- Works without Wi-Fi: the knob, pod and Bluetooth do not need a router.

## Folders

| Folder | Contents |
|---|---|
| [hardware/fan-driver](hardware/fan-driver) | KiCad project, schematic PDF, **Gerber zip** (`fab/`), parts list |
| [hardware/room-pod](hardware/room-pod) | Same for the sensor/blaster board |
| [hardware/tools](hardware/tools) | Scripts that generate both boards from [design.py](hardware/tools/design.py) |
| [prototype](prototype) | Proof-of-concept boards, their ESP-IDF firmware, inventory |
| [app](app) | SmartKnob Studio, the laptop app for the prototype (Bluetooth, Wi-Fi setup, schedules, updates) |
| [firmware](firmware) | Product firmware (ESP-IDF): [dial](firmware/dial) knob, [room_pod](firmware/room_pod), shared code, logic tests |
| [backup/arduino](backup/arduino/README.md) | The first, Arduino version of the product firmware, kept as a backup |
| [mechanical](mechanical) | Printable enclosures (STL) and their generator |
| [tools](tools) | Firmware build script |
| [docs](docs) | [Ordering](docs/ORDERING.md) · [Install and safety](docs/INSTALL_AND_SAFETY.md) · [Setup](docs/SETUP.md) · [Design notes](docs/DESIGN.md) · [License review](docs/LICENSE_REVIEW.md) |

## Suggested order

1. Measure your switch box ([Will it fit?](docs/INSTALL_AND_SAFETY.md#will-it-fit)).
2. Buy an M5Stack Dial and try the firmware on your desk over USB.
3. [Order](docs/ORDERING.md) the room pod first. It is low-voltage and safe to experiment with.
4. Have the fan-driver design reviewed, then order it.

## Rebuilding

```
python hardware/tools/build.py            # schematics, PCBs, checks, Gerbers (needs KiCad 10)
python hardware/tools/build.py --export   # after editing a board by hand in KiCad
git submodule update --init               # once: the M5GFX and MQTT libraries
python tools/build_firmware.py            # logic tests + build knob and pod (ESP-IDF 6.0 terminal, g++)
```

A full `build.py` run overwrites the schematics and PCBs, including any hand edits. Use `--export` to keep them.

## About the earlier work in the parent folder

Do not manufacture from it. `output/smart_home_motherboard.kicad_pcb` contains only an outline and a zone, with no components or tracks. At least one of the earlier schematic images feeds the zero-cross detector from 3.3 V instead of mains. This project is a new design and does not reuse those files.
