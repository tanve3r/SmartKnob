# SmartKnob Studio

A laptop app for the knob: the final product (M5Stack Dial and room pod) and the prototype. It connects over Bluetooth, shows live data, sets automatic on/off times, sets up Wi-Fi and updates firmware over Bluetooth or Wi-Fi.

> **Tested in demo mode only.** It has not yet talked to a real ESP32.

![Dashboard](../docs/images/app/dashboard.png)

## Start it

Double-click **Start SmartKnob Studio.cmd** (needs Python 3). It serves the app to this computer only, at `http://localhost:8765`, and opens it in its own Edge window. Keep the black window open while you use it.

No knob yet? Click **Try the demo**, which runs a simulated one.

You need Edge or Chrome (for Web Bluetooth) and a laptop with Bluetooth. Nothing is installed and nothing is sent to the internet.

## Connect the first time

1. Flash the [knob](../firmware/dial) and [room pod](../firmware/room_pod) ([setup](../docs/SETUP.md)), or the [prototype firmware](../prototype/firmware), **once over USB**. Later updates can go over the air.
2. Turn Bluetooth on in Windows, click **Connect over Bluetooth** and pick *SmartKnob-xxxxxx* (the prototype is *SmartKnob-POC*).
3. When asked for a code, type the 6 digits shown on the knob's screen (or in the serial monitor). Windows remembers the pairing.

If pairing fails, remove the SmartKnob in Windows **Settings → Bluetooth & devices**, restart the knob and try again. Only one laptop or phone can be connected at a time.

## Pages

| Page | What you can do |
|---|---|
| Dashboard | Speed, Manual / Auto / Schedule mode, target temperature, humidity, CO2 and open-window warning, history chart, CSV export |
| Automation | Up to 8 rules: days, start and end time, and *set speed*, *keep temperature* or *turn off* |
| Wi-Fi | Scan, pick a network and send its password; forget it |
| Firmware update | Update the knob or, through it, the room pod, over Bluetooth or Wi-Fi |
| Fan & remote | Fan type (ordinary, IR, and on the final product 433 MHz or Atomberg); learn and send remote keys |
| Settings | Set the knob clock from the laptop, pair the room pod, restart, activity log |

![Automation](../docs/images/app/automation.png)

The schedule runs **on the knob**, so it works with the laptop off. It needs the time: the app sets it on every connect, the clock chip keeps it, and Wi-Fi syncs it from the internet.

History is recorded only while the app is open and connected.

## Updating the firmware

| Device | Project | Update file |
|---|---|---|
| Knob (M5Stack Dial) | [firmware/dial](../firmware/dial) | `build\smartknob_dial.bin` |
| Room pod | [firmware/room_pod](../firmware/room_pod) | `build\smartknob_pod.bin` |
| Prototype | [prototype/firmware](../prototype/firmware) | `build\smartknob_poc.bin` |

1. Change the code and raise `PROJECT_VER` in that project's `CMakeLists.txt`, so you can see the update happened.
2. `idf.py build`.
3. In the app: **Firmware update**, choose the file, pick Bluetooth (about 1–2 minutes, expected) or Wi-Fi, press **Install**.

The knob writes to its spare slot, checks the image and only then switches. If the new firmware fails to run for 10 seconds, the next restart goes back to the old one.

A pod file is first stored on the knob, then sent to the pod over its signed ESP-NOW link. The pod checks it before switching, and goes back to the old version if the new one cannot reach the knob within 3 minutes. Keep both powered until the app says it is done.

## Security

- Commands, Wi-Fi passwords and firmware need a **paired, encrypted** Bluetooth link with the on-screen code.
- Wi-Fi updates also need a random token that the knob gives out only over that link. The file itself travels over plain HTTP, so use your own network, not a public one.
- Anyone nearby can read the sensor values, the Wi-Fi name and IP address when no one else is connected.
- Firmware is not signed. This is a prototype: don't use it as a finished product's update system.

## Protocol

Service `5b4b0000-7a1e-4c3b-9e8a-1f2d3c4b5a69`, characteristics `5b4bNNNN-…` with the same ending:

| NNNN | Use | Access |
|---|---|---|
| 0001 | Status, once a second | notify |
| 0002 | Commands (JSON, up to 512 bytes) | write, paired |
| 0003 | Replies and events | notify |
| 0004 | Firmware bytes | write with response, paired |

Notifications may be split; the first byte of each piece is `1` on the last one.

A command is `{"id":1,"cmd":"set","speed":2}` and the reply `{"id":1,"ok":true}` or `{"id":1,"ok":false,"error":"…"}`.

| `cmd` | Fields |
|---|---|
| `hello` | `time` (Unix seconds), `tz` (minutes east of UTC) → `info` |
| `set` | any of `speed`, `mode` (`manual`/`auto`/`schedule`), `target`, `kind` (`ordinary`/`ir`/`rf`/`atomberg`), `offOutside`, `remoteLevels`, `atombergIp` (the prototype knows only `ordinary`/`ir` and ignores the last two) |
| `snooze` | silence the CO2 alarm for 15 minutes |
| `getRules`, `setRules` | `rules`: arrays of `[enabled, days, start, end, action, speed, target×10]`. `days` bit 0 = Sunday; times in minutes after midnight; action 0 off, 1 speed, 2 temperature |
| `wifiScan`, `wifiConnect`, `wifiForget` | `ssid`, `password` |
| `pairPod` | final product only: pair the room pod |
| `learn`, `sendKey` | `key` 0–10 (Power, On, Off, +, −, Speed 1–6) |
| `otaBegin`, `otaEnd`, `otaAbort` | `size`, and `target: "pod"` to update the room pod |
| `otaToken` | → `url`, `token` for `POST /ota` (`/ota?target=pod` for the pod) with header `X-OTA-Token` |
| `reboot` | |

The final product's status adds `remoteLevels`, `atombergIp` and `pod`: `paired`, `pairing`, `online`, `version` and `ota` (`state` `idle`/`sending`/`restarting`/`done`/`failed`, `sent`, `size`, `error`).

The firmware side is in command_service ([final](../firmware/dial/app_modules/application/command_service/command_service.cpp), [prototype](../prototype/firmware/app_modules/application/command_service/command_service.cpp)) and [ble_service](../firmware/components/ble_service/ble_service.cpp).
