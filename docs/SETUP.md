# Software setup (final product)

The knob (M5Stack Dial) and room pod run ESP-IDF firmware. The laptop app, [SmartKnob Studio](../app/README.md), controls both and updates them over the air.

> **Not yet tested on hardware.** The firmware builds and the app works in its simulator, but neither has run on a real Dial or pod.

## Install the tools

1. ESP-IDF 6.0 (on this laptop: `C:\Espressif\tools\Microsoft.v6.0.PowerShell_profile.ps1`). The VS Code ESP-IDF extension also works.
2. Fetch the display and MQTT libraries once, from the repository folder:
   ```
   git submodule update --init
   ```

## Flash over USB (first time only)

In an ESP-IDF PowerShell, replacing `COM5` with the board's port in Device Manager:

```
cd firmware\dial
idf.py -p COM5 flash monitor
```

```
cd firmware\room_pod
idf.py -p COM6 flash monitor
```

| | Knob | Room pod |
|---|---|---|
| Project | `firmware/dial` | `firmware/room_pod` |
| Chip | ESP32-S3 (M5Stack Dial) | ESP32-C3 (room-pod PCB) |
| Update file | `build\smartknob_dial.bin` | `build\smartknob_pod.bin` |

The first flash installs the two-slot layout that over-the-air updates need. If a board is not detected, hold **BOOT**, tap **RESET**, release BOOT and try again. In VS Code, open the `firmware\dial` or `firmware\room_pod` folder (not the repository root).

## First use

**Controls:** turn = speed (or target temperature in auto). Press = switch manual/auto, or snooze a warning for 15 minutes. Hold = menu / back.

1. **Connect the app:** run [Start SmartKnob Studio.cmd](<../app/Start SmartKnob Studio.cmd>), click **Connect over Bluetooth**, pick *SmartKnob-xxxxxx* and type the code shown on the knob.
2. **Pair the pod:** app *Settings → Pair room pod* (or knob menu → *Pair room pod*), then hold the pod's BOOT button for 3 s until its LEDs blink. Pair at home with no one else nearby setting up devices: the pairing key is sent over the air once.
3. **Fan type:** app *Fan & remote* (or menu → *Fan type*).
4. **Wi-Fi:** app *Wi-Fi* page. Without the app: menu → *Setup hotspot*, join the shown network with the shown password, open `http://192.168.4.1`, log in as `admin` with the same password and save your home Wi-Fi. Restart the knob to turn the hotspot off.
5. **Web page:** menu → *Phone / Wi-Fi* shows the address and password. It is plain HTTP for your home network; do not forward it to the internet.

## Test with the app

Do these with the fan driver **not** connected to mains.

| Check | Pass when |
|---|---|
| Dashboard | Temperature, humidity and CO₂ appear; speed buttons change the knob's screen and the knob's ring changes the app |
| Settings | Room pod shows online with its version; the clock matches the laptop |
| Automation | A rule for the current time takes over in *Schedule* mode |
| Wi-Fi | Scan finds your network; the knob joins it |
| Fan & remote | Learn and send a key with the original remote pointed at the pod |
| Firmware update, knob | Raise `PROJECT_VER` in `firmware\dial\CMakeLists.txt`, build, install `smartknob_dial.bin` over Bluetooth, then over Wi-Fi |
| Firmware update, pod | Same with `firmware\room_pod` and `smartknob_pod.bin`; the knob passes it on to the pod |

## Remote-control fans

In the remote and Atomberg modes the fan driver **always passes full mains** to the fan, because electronic fans need it. Choose these modes only for electronic (BLDC) fans, and leave J2 (capacitors) empty for them. An ordinary fan would run at full speed even when the knob says off. Set the fan type before first turning the knob.
1. Set the fan type to *Infrared remote* or *433 MHz remote*. The pod must be paired and within line of sight of the fan.
2. Set how many speeds your remote has.
3. Choose a key to learn (app *Fan & remote*, or menu → *Learn remote*), then point the original remote at the pod from 10–20 cm and press that key once (for 433 MHz, hold it). Bend the pod's receiver (U6) to face the lid opening.
4. Learn **On**, **Off** and each **Speed** key if your remote has them. With only a Power toggle and +/−, the knob has to guess the fan's state, and using the original remote will put it out of step.

433 MHz needs the optional modules on J2 (transmit) and J3 (receive). Rolling-code remotes cannot be copied.

If the knob cannot reach the pod (for example just after a restart), its screen shows *waiting for pod* and it sends the change once the pod answers.

## Atomberg smart fans

Choose *Atomberg Wi-Fi*. The fan must be on the same network. The knob finds it from the fan's broadcasts; if you have more than one Atomberg fan, enter the right IP address in the app or on the web page. This uses the fan's local UDP interface (port 5600), which Atomberg could change in a firmware update.

## Home Assistant

Enter your MQTT broker on the web page. The knob announces a fan, an auto-mode switch, target temperature, temperature, humidity, CO2 and an "open windows" sensor. Alexa and Google voice control are available through Home Assistant; there is no direct integration.

## Calibration

- **Temperature:** after an hour of running, compare the pod with a good thermometer and set `TemperatureOffsetC` in `firmware/room_pod/app_modules/config/board_config/board_config.h`.
- **CO2:** the SCD41 calibrates itself on the assumption that it sees fresh outdoor-level air at least once a week. Open the windows fully now and then. In a room that never airs out, readings will drift low.
- Mount the pod at breathing height, away from the kitchen, direct sun and where people breathe straight onto it.

## Updating

Use the app's *Firmware update* page (see [app guide](../app/README.md#updating-the-firmware)). Keep power on until it reports done. If new firmware cannot start (knob) or cannot reach the knob (pod), the old version comes back.

## Arduino backup

The first, Arduino version of this firmware is in [backup/arduino](../backup/arduino/README.md), with its own instructions. It does not work with SmartKnob Studio.
