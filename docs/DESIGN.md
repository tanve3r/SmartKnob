# Design notes

## Choices

| Choice | Reason |
|---|---|
| M5Stack Dial as the head | Proven ring encoder and round screen. A home-made rotating ring would need several mechanical revisions |
| Capacitor steps, not a TRIAC dimmer | No motor hum and no heat sink; also full mains for electronic fans by closing one relay |
| Separate room pod | True temperature and CO2 readings, and line of sight for infrared |
| CO2 (SCD41), not an oxygen sensor | CO2 rises long before oxygen falls measurably, so it is the practical ventilation signal |
| Neutral wire required | Wi-Fi needs continuous power; powering through the fan would be unreliable |

## Fan driver

```
L ─ F1 ─┬─ RV1 ─ N
        ├─ PS1 (IRM-03-12) ─ 12 V, isolated
        ├─ K1 ─ R1 10Ω ─ [2.2 µF, external] ─┐
        ├─ K2 ─ R2 10Ω ─ [3.3 µF, external] ─┼─ FAN
        └─ K3 ───────────────────────────────┘
R3, R4 (220 k) sit across the two capacitors.  U1 (ULN2003A) drives the relay coils.
```

| Dial pin | Net | Relay |
|---|---|---|
| G13 (PORT.A) | CTRL1 | K1, 2.2 µF |
| G15 (PORT.A) | CTRL2 | K2, 3.3 µF |
| G1 (PORT.B) | CTRL3 | K3, full power |

## Room pod

ESP32-C3-WROOM-02, AP2112K 3.3 V regulator, USB-C with ESD protection.

| GPIO | Use |
|---|---|
| 4 / 5 | I²C: SCD41 (0x62), SHT40 (0x44) |
| 6 | Infrared LEDs (via AO3400A) |
| 7 | Infrared receiver (TSOP38238) |
| 10 / 3 | 433 MHz transmit / receive (optional) |
| 0 / 1 | Green / red LED |
| 9 | BOOT / pair button |

A slot separates the CO2 sensor from the warm electronics.

## Knob to pod link

ESP-NOW. Every message after pairing carries a truncated HMAC-SHA256 and an increasing sequence number, so other devices cannot forge or replay fan commands. Messages are not encrypted, and the pairing key is exchanged in the clear during the 60 s pairing window. If you erase the pod's flash, pair it again.

## Thresholds

| | Value |
|---|---|
| CO2 stuffy / poor / very poor | 1000 / 1400 / 2000 ppm (100 ppm hysteresis) |
| Auto mode | one speed step per 0.75 °C above target; at most one change per minute |
| Sensor data considered stale | 90 s. Auto mode then holds its speed and the screen says the pod is offline |

Change them in [knobcore.h](../firmware/libraries/knobcore/src/knobcore.h) and [knobcore.cpp](../firmware/libraries/knobcore/src/knobcore.cpp).

## What has and has not been checked

Checked: KiCad ERC and DRC (no errors; three silkscreen warnings on the pod where the antenna module and an LED overhang the top edge); schematic netlists match the design definition; PCB matches the schematic; logic tests for relay sequencing, auto mode, CO2 warnings, remote planning and message authentication; both firmwares compile.

Not checked: anything on real hardware, including relay and capacitor behaviour with your fan, temperatures, EMC and surge immunity, radio range, Bluetooth and web pages in a browser, IR/RF learning, the Atomberg and Home Assistant links, and enclosure fit. The PCBs were routed by a script; a review by an experienced PCB designer is worthwhile.
