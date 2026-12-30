# Arduino firmware (backup)

The first version of the final product firmware, kept as it was. The current firmware is ESP-IDF: see [docs/SETUP.md](../../docs/SETUP.md).

- It does **not** work with SmartKnob Studio. Set up Wi-Fi with [bluetooth-setup.html](bluetooth-setup.html) or the knob's hotspot.
- Don't mix versions: an Arduino knob goes with an Arduino pod.
- The folder is self-contained, with its own copy of the shared library.

| Folder or file | Contents |
|---|---|
| [knob](knob) | M5Stack Dial sketch |
| [pod](pod) | Room-pod sketch |
| [libraries/knobcore](libraries/knobcore) | Shared control logic, as the sketches were written for it |
| [test](test) | Logic tests that run on a PC |
| [build_firmware.py](build_firmware.py) | `python backup/arduino/build_firmware.py`: tests, then compiles both sketches |

Paths below are from the repository folder.

## Install the tools

1. Arduino IDE (2.x, or 1.8.19).
2. Boards Manager: **esp32 by Espressif Systems 3.3.x**.
3. Library Manager (versions used to build this project):

| Library | Version |
|---|---|
| M5Dial | 1.0.3 |
| M5Unified | 0.2.29 |
| M5GFX | 0.2.36 |
| NimBLE-Arduino | 2.3.9 |
| ArduinoJson | 7.4.2 |
| PubSubClient | 2.8 |
| Sensirion I2C SCD4x | 1.1.0 |
| Sensirion I2C SHT4x | 1.1.2 |
| Sensirion Core | 0.7.3 |

4. Copy `backup/arduino/libraries/knobcore` into your sketchbook's `libraries` folder (usually `Documents\Arduino\libraries`).

## Flash

| | Knob | Room pod |
|---|---|---|
| Sketch | `backup/arduino/knob/knob.ino` | `backup/arduino/pod/pod.ino` |
| Board | M5Dial | ESP32C3 Dev Module |
| Partition Scheme | 8M with spiffs (3MB APP/1.5MB SPIFFS) | Minimal SPIFFS (1.9MB APP with OTA) |
| USB CDC On Boot | Enabled | Enabled |

If the pod is not detected the first time: hold **BOOT**, tap **RESET**, release BOOT, then upload.

## First use

**Controls:** turn = speed (manual) or target temperature (auto). Press = switch manual/auto, or snooze a warning for 15 minutes. Hold = menu / back.

1. **Fan type:** menu → *Fan type*.
2. **Pair the pod:** menu → *Pair room pod*, then hold the pod's BOOT button for 3 s until its LEDs blink. Pair at home with no one else nearby setting up devices: the pairing key is sent over the air once.
3. **Wi-Fi**, either way:
   - Menu → *Setup hotspot*. Join the shown network using the shown password, open `http://192.168.4.1`, log in as `admin` with the same password, and save your home Wi-Fi. Restart the knob to turn the hotspot off.
   - Or open [bluetooth-setup.html](bluetooth-setup.html) in Chrome or Edge on a laptop or Android phone. Enter the code shown on the knob when asked. iPhone Safari does not support Web Bluetooth.
4. **Web page:** menu → *Phone / Wi-Fi* shows the address and password. It is plain HTTP for your home network; do not forward it to the internet.

## Remote-control fans

In the remote and Atomberg modes the fan driver **always passes full mains** to the fan, because electronic fans need it. Choose these modes only for electronic (BLDC) fans, and leave J2 (capacitors) empty for them. An ordinary fan would run at full speed even when the knob says off. Set the fan type before first turning the knob.
1. Set the fan type to *IR remote* or *433 MHz remote*. The pod must be paired and within line of sight of the fan.
2. On the web page, set how many speeds your remote has.
3. Menu → *Learn remote*, choose a key, then point the original remote at the pod from 10–20 cm and press that key once (for 433 MHz, hold it). Bend the pod's receiver (U6) to face the lid opening.
4. Learn **On**, **Off** and each **Speed** key if your remote has them. With only a Power toggle and +/−, the knob has to guess the fan's state, and using the original remote will put it out of step.

433 MHz needs the optional modules on J2 (transmit) and J3 (receive). Rolling-code remotes cannot be copied.

## Atomberg smart fans

Choose *Atomberg Wi-Fi*. The fan must be on the same network. The knob finds it from the fan's broadcasts; if you have more than one Atomberg fan, type the right IP address on the web page. This uses the fan's local UDP interface (port 5600), which Atomberg could change in a firmware update.

## Home Assistant

Enter your MQTT broker on the web page. The knob announces a fan, an auto-mode switch, target temperature, temperature, humidity, CO2 and an "open windows" sensor. Alexa and Google voice control are available through Home Assistant; there is no direct integration.

## Calibration

- **Temperature:** after an hour of running, compare the pod with a good thermometer and set `TemperatureOffsetC` in `pod.ino`.
- **CO2:** the SCD41 calibrates itself on the assumption that it sees fresh outdoor-level air at least once a week. Open the windows fully now and then. In a room that never airs out, readings will drift low.
- Mount the pod at breathing height, away from the kitchen, direct sun and where people breathe straight onto it.

## Updating

After the first USB upload, both can be updated from the IDE. The knob also accepts network (OTA) uploads with the web password. The pod updates over USB only.
