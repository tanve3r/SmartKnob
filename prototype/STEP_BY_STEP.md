# Prototype: step-by-step guide

Work through the phases in order and tick the boxes. **Do not go on while a step fails.** Nothing here has been run on real hardware yet, so expect to fix some things.

| What you flash | On what | From | Tool |
|---|---|---|---|
| Prototype firmware | ESP32-S3-DevKitC-1 | [prototype/firmware](firmware) | ESP-IDF 6.0 |
| Prototype updates and settings | same board, over the air | [app](../app/README.md) | SmartKnob Studio |
| Later: knob firmware | M5Stack Dial | [firmware/knob](../firmware/knob) | Arduino |
| Later: room-pod firmware | Room pod | [firmware/pod](../firmware/pod) | Arduino |

---

## Phase 0: before you order the PCB

Do this first. You only need the DevKitC and a USB cable, and it catches wiring and module surprises **before** you pay for a board.

### 0.1 Buy the missing parts
- [ ] Order items 1–4 and 8 from [INVENTORY.md](INVENTORY.md): SCD41, EC11 encoder, BC547, button, micro-USB data cable.

### 0.2 Flash the bare DevKitC
1. Plug the cable into the DevKitC port marked **UART**.
2. In Device Manager → Ports, note the COM number (for example `COM5`).
3. In PowerShell:
   ```
   . "C:\Espressif\tools\Microsoft.v6.0.PowerShell_profile.ps1"
   cd C:\TanUsage\Personal\smart_home_motherboard\NewSmartknob\prototype\firmware
   idf.py build
   idf.py -p COM5 flash monitor
   ```
4. To leave the monitor press `Ctrl+]`.

This first flash **must** be over USB: it installs the two-slot flash layout that updates over the air need. If you flashed an older version of this firmware, run `idf.py -p COM5 erase-flash flash monitor` once.

- [ ] The monitor shows `SmartKnob POC` and `Select a test`.
- [ ] Typing `n` / `p` moves through the menu, `e` opens an item, `b` goes back.

The VS Code ESP-IDF extension also works: open the `prototype\firmware` folder, pick the COM port, then *Build, Flash and Monitor*.

### 0.3 Try each module on a breadboard

Unplug USB before every wiring change. The firmware only looks for modules at start-up, so press RESET after plugging something in.

| Module | Connect to the DevKitC |
|---|---|
| OLED, BME280, DS3231, SCD41 | VCC → 3V3, GND → GND, SDA → GPIO8, SCL → GPIO9 |
| DS18B20 module | S → GPIO15, V → 3V3, G → GND (add 4.7 kΩ from S to 3V3 if the module has no resistor) |
| IR receiver TSOP38238 | OUT → GPIO16, GND → GND, VS → 3V3 |
| IR transmitter module | S → GPIO17, V → 3V3, G → GND |
| Encoder | A → GPIO4, B → GPIO5, SW → GPIO6, common pins → GND |
| LED + 330 Ω | GPIO10, 11, 12 or 13 → resistor → LED → GND |

**Check the IR transmitter module for a resistor.** If it has none, put 220 Ω in series with the S wire.

- [ ] *6 I2C scan* shows `3c`, `76` or `77`, `68` and `62`.
- [ ] *5 Sensors* shows believable values.
- [ ] *4 IR remote* learns and replays a key (Phase 4 explains how).

### 0.3b Try the laptop app on the bare DevKitC
You don't need the PCB for this. Do [Phase 3b](#phase-3b-the-laptop-app) now: Bluetooth, Wi-Fi and updates work with no modules attached.

### 0.4 Check the sockets match your modules
- [ ] Print [motherboard-fit-check-1to1.pdf](motherboard/motherboard-fit-check-1to1.pdf) at **100 % scale** (not "fit to page"). Confirm that two holes 22.86 mm apart match the DevKitC rows.
- [ ] Lay every module on its socket and compare the pin labels ([table](README.md#before-you-order-check-your-modules)).
- [ ] Note any module that doesn't match. It will use the JST cable connector instead.

---

## Phase 1: order the PCB

- [ ] Upload [motherboard-gerbers.zip](motherboard/fab/motherboard-gerbers.zip) to JLCPCB, PCBWay or an Indian fab.
- [ ] Settings: 2 layers, 160 × 110 mm, 1.6 mm FR-4, 1 oz copper, lead-free HASL, any colour. Order the minimum quantity.
- [ ] Look at the fab's preview: outline, 4 corner holes, two rows of 22 holes for the DevKitC.
- [ ] Ordinary fans only: also order [mains-test-gerbers.zip](mains-test/fab/mains-test-gerbers.zip) (110 × 85 mm). Do this **after** the motherboard works, so lessons can be applied.

## Phase 2: when the board arrives

### 2.1 Inspect
- [ ] No cracked or bridged tracks, all holes drilled.

### 2.2 Solder, lowest parts first
1. Resistors (check each value with a multimeter).
2. Capacitors (the 10 µF has a stripe on its **minus** side), BC547 (flat face as printed).
3. LEDs (long leg is **+**, goes to the round pad).
4. Female headers: two 22-pin strips for the DevKitC, then module sockets. Put a module or DevKitC into the strips while soldering so they stay straight.
5. JST sockets, male headers, encoder, button, buzzer (check its **+** mark), IR receiver.

Square pad = pin 1.

### 2.3 Check before any module goes in
With nothing plugged in, use the multimeter:
- [ ] J8 pin 5 (3V3) to pin 6 (GND): **not** a short.
- [ ] J4 pin 6 (5V) to pin 1 (GND): **not** a short.
- [ ] Leave JP1 **open** (no jumper).

### 2.4 First power
1. Plug in **only** the DevKitC (antenna towards the top edge) and USB.
2. - [ ] J8 pin 5 → GND reads about 3.3 V. J4 pin 6 → GND reads about 5 V (slightly less is normal).
3. - [ ] The green **3V3** LED lights.
4. Unplug. Add the OLED, plug in, check the menu appears on the screen.
5. Unplug. Add the other modules **one at a time**, checking the menu still appears after each.

If anything gets hot or smells, unplug at once.

---

## Phase 3: test every part

**Controls:** turn = move, press = select, BTN = back.
No knob yet? BOOT short = next, BOOT long = select (in the menu) or back (in a screen). Inside a screen, use `e` in the serial monitor to select.

| Do this | Pass when | If it fails |
|---|---|---|
| *6 I2C scan* | `3c`, `76/77`, `68`, `57`, `62` | Missing one: check its socket labels and solder. OLED shows `3d`: change `0x3C` in `oled_driver.cpp` |
| *5 Sensors* | Temperature within a few degrees of the room; humidity and CO2 believable | DS18B20 `nan`: turn the module round or use its cable |
| *7 LEDs + buzzer* | Turning lights green, orange, red, white in turn; pressing beeps | LED reversed; buzzer: check BC547 and buzzer polarity |
| *8 Knob + buttons* | One count per click, both directions | Two clicks per count: change `4` / `-4` to `2` / `-2` in `input_driver.cpp`. Backwards: swap EncoderA and EncoderB in `board_config.h` |
| *10 Wi-Fi + BLE* | Shows the Bluetooth name, Wi-Fi state and firmware version | Set up Wi-Fi from the app (Phase 3b) |

The clock shows `RTC not set` until the app connects once.

---

## Phase 3b: the laptop app

Start [SmartKnob Studio](../app/README.md): double-click `app\Start SmartKnob Studio.cmd`. Try **Try the demo** first to see how it works.

**Bluetooth**
1. - [ ] **Connect over Bluetooth** → pick *SmartKnob-POC* → type the 6-digit code from the OLED or serial monitor.
2. - [ ] The dashboard updates every second. Changing the speed in the app changes it on the knob.
3. - [ ] Press RESET on the board: the app reconnects by itself.

**Wi-Fi**
1. - [ ] *Wi-Fi* → **Scan** → pick your 2.4 GHz network → enter the password → *Connected* with an IP address.
2. - [ ] A wrong password shows *wrong password*.
3. - [ ] Restart the board: it reconnects to Wi-Fi by itself.

**Updates over the air**
1. Change `PROJECT_VER` in `prototype\firmware\CMakeLists.txt` to `1.1.1` and run `idf.py build` (do **not** flash).
2. - [ ] *Firmware update* → choose `build\smartknob_poc.bin` → **Bluetooth** → the knob restarts and shows `1.1.1`.
3. - [ ] Set `1.1.2`, build, and update with **Wi-Fi** (faster).
4. - [ ] Start an update and press **Cancel**: the old version is still running.
5. - [ ] Start an update and pull the USB cable halfway: after reconnecting power, the old version starts.

**Schedule**
1. - [ ] *Automation* → add a rule starting a few minutes from now (*Set speed 3*) → **Save** → switch on **Run the schedule**.
2. - [ ] The speed changes at the start time, and the fan switches off at the end time.
3. - [ ] Turn the knob during the rule: your choice stays until the next time window.
4. - [ ] Disconnect the app: the schedule still runs.

---

## Phase 4: BLDC fan (Atomberg and similar)

The fan stays on its normal full mains. **Do not** wire it through any board.

1. - [ ] Turn the fan's supply on, and switch it **off with its own remote**.
2. *2 Fan type* → change to **IR remote**. Go back.
3. *4 IR remote*. For each of **Power**, **Speed 1**, **Speed 2**, **Speed 3**, **Speed 4**:
   - turn to the key, press to learn,
   - point the fan remote at the receiver from 10–20 cm and press that key once.
4. - [ ] Press on a learned key: the fan reacts. Hold the board within 1–2 m of the fan, IR module pointing at it.
5. - [ ] *3 Fan speed*: turning changes the fan's speed about half a second after you stop.
6. - [ ] Going back turns the fan off.

You can do steps 2–4 from the app's *Fan & remote* page instead.

Tips:
- Learned keys are kept after power-off. To forget them: `idf.py -p COM5 erase-flash flash` (this also forgets Wi-Fi, pairing and schedules).
- Nothing received: your remote may be radio (RF), not infrared. Check that a phone camera sees it flash.
- Short range: that is the small module. The final room pod has a stronger driver.
- Power is often a toggle. If the fan and the board get out of step, reset the fan with its remote.

## Phase 5: the smart behaviour

The knob keeps controlling the fan and watching CO2 whichever screen is open, except during the fan, TRIAC and LED tests.

1. Open *1 Smart mode* and press (serial: `e`) until it shows `auto`.
2. - [ ] Turn the knob to set the target **below** the room temperature (serial: `p`). The fan speed goes up. It changes at most once a minute.
3. - [ ] Set it well above: the speed drops and the fan stops.
4. - [ ] Wait for the CO2 value, then breathe gently near the SCD41. Orange LED above 1000 ppm; red LED, beeps and `OPEN THE WINDOWS!` above 1400 ppm.
5. - [ ] Press to silence; fresh air brings the value back down.
6. - [ ] Switch to `manual`: turning now changes the speed. Power off and on: the mode and speed come back.

Leave it running for a few hours. Note any reset, freeze or odd reading.

---

## Phase 6: ordinary fan (only if you need it)

### 6.1 Relay module, **no mains**
- [ ] Wire J4 to the module: GND, IN1–IN4, 5V.
- [ ] *2 Fan type* → Ordinary; *3 Fan speed*: 1 = IN1, 2 = IN2, 3 = IN1+IN2, 4 = IN3, with a pause between changes.
- If the relays are on at start-up, set `RelayActiveLow = false` in `board_config.h`.

Do not connect mains or capacitors to this module. Capacitor speed control is tested later on the final fan-driver board.

### 6.2 Mains board (230 V: get a qualified person to check it)

> **Reminder before you start:** open a chat, attach this file and say **"starting mains board testing"**. Go through the safety checks **before** connecting anything to 230 V.

Build and check:
- [ ] Solder; bend the optocoupler legs to 10.16 mm and the outer TRIAC legs to 5.08 mm.
- [ ] Unpowered: no short between the L and N screws. Every mains screw to every J3 pin reads **open**.
- [ ] Mount in an insulating box with nylon screws. Fit the fuse.
- [ ] Connect the 4-pin JST cable to the motherboard, pin 1 to pin 1.

Power up, board closed:
- [ ] USB **unplugged**. Fit the **JP1** jumper (the motherboard is powered by the mains board).
- [ ] Connect a 40 W filament lamp to *FAN - N*. Use a socket protected by an RCD.
- [ ] Switch on. The OLED starts.
- [ ] *9 TRIAC*: about **100** zero crossings per second. Turning changes the lamp's brightness in 5 % steps; 0 is off.
- [ ] Switch off. Replace the lamp with one fan (100 W or less). Test briefly; some hum is normal with TRIAC control.

**Never touch the board while powered, and never plug USB in with JP1 fitted.**

---

## Phase 7: record results, then decide

| Item | Result | Notes |
|---|---|---|
| Sensors and display | | |
| Knob and buttons | | |
| Wi-Fi and Bluetooth | | |
| App, updates over the air, schedule | | |
| IR learn and fan control, range | | |
| Auto mode and CO2 warnings | | |
| Mains board (if used) | | |

## Phase 8: move to the final product

**For a BLDC fan:**
1. Buy the M5Stack Dial and flash [knob.ino](../firmware/knob/knob.ino) ([SETUP.md](../docs/SETUP.md)). Power it from USB.
2. Order the [room pod](../docs/ORDERING.md) (assembled, because of the SCD41), flash [pod.ino](../firmware/pod/pod.ino), pair and learn the remote.
3. No fan-driver board is needed (a power-only build is optional: [Install and safety](../docs/INSTALL_AND_SAFETY.md)).

**For an ordinary fan:** do the above, then have the fan driver reviewed by an electrician, [measure your switch box](../docs/INSTALL_AND_SAFETY.md#will-it-fit), and order it.

The final knob firmware is Arduino-based. Porting it to ESP-IDF, like the prototype, is a sensible next software task once the hardware is proven.
