# Ordering the PCBs and parts

## PCBs

Upload each zip to a PCB maker (JLCPCB, PCBWay, or an Indian fab such as PCB Power):

| | Fan driver | Room pod |
|---|---|---|
| File | [fan-driver-gerbers.zip](../hardware/fan-driver/fab/fan-driver-gerbers.zip) | [room-pod-gerbers.zip](../hardware/room-pod/fab/room-pod-gerbers.zip) |
| Size | 70 × 56 mm | 68 × 48 mm (has one internal slot) |
| Layers | 2 | 2 |
| Thickness | 1.6 mm | 1.6 mm |
| Copper | 1 oz | 1 oz |
| Material | FR-4 (ask for UL 94 V-0) | FR-4 |
| Smallest track / gap | 0.4 / 0.25 mm | 0.2 / 0.15 mm |
| Smallest hole | 0.5 mm | 0.3 mm |
| Finish | Lead-free HASL | ENIG recommended (fine-pitch parts) |

Check the maker's Gerber preview before paying: outline, the pod's slot, and drill holes should all appear.

## Assembly

- **Fan driver:** almost all through-hole. Solder it yourself or have a local technician do it. The SMD parts are only U1 and C2.
- **Room pod:** the SCD41 and SHT40 have pads underneath or too small for a plain iron. Order it assembled (PCBA), or use hot air or a hot plate. For PCBA upload the Gerbers, [room-pod-bom.csv](../hardware/room-pod/fab/room-pod-bom.csv) and [room-pod-positions.csv](../hardware/room-pod/fab/room-pod-positions.csv). Map each part number to the assembler's catalogue, and check part rotation in their preview.
- Do not wash or coat the SCD41, and do not cover its white membrane.

## Parts on the boards

Full lists with quantities and footprints:
[fan-driver-bom.csv](../hardware/fan-driver/fab/fan-driver-bom.csv) · [room-pod-bom.csv](../hardware/room-pod/fab/room-pod-bom.csv)

Buy these from an authorised distributor (Mouser, Digi-Key, element14). Fake mains parts are common and dangerous:

- MEAN WELL **IRM-03-12** power module
- Omron **G5NB-1A-E DC12** relays (3)
- **Littelfuse 395** series 1 A time-lag fuse, 250 V
- **10D471K** varistor
- 10 Ω 2 W **fusible** wirewound resistors (2)
- 220 kΩ 1 W resistors rated **500 V or more** (2)

The KF128-7.5 screw terminals are a generic part. Compare its drawing with the footprint (7.5 mm pitch, 1.3 mm holes) before ordering in quantity.

## Parts not on the boards

| Qty | Item | Notes |
|---|---|---|
| 1 | M5Stack **Dial** (SKU K130) | Knob, screen, ESP32-S3. 51 × 51 mm |
| 1 | Fan-regulator **capacitor block, 2.2 µF + 3.3 µF, 400 VAC or more** | Sold as a regulator spare (2.25 + 3.15 µF is also fine). Only needed for ordinary fans |
| 2 | Grove-to-female-jumper cables | Dial PORT.A and PORT.B to J4 and J5 |
| 2 | Wires, about 0.25 mm² | 12 V from J3 to the Dial's rear terminal (plug comes with the Dial) |
| – | 1 mm² mains-rated wire | Supply and fan connections |
| 1 | 5 V USB charger (1 A) and USB-C cable | Powers the room pod |
| 6 | M2 × 6 mm self-tapping screws | 2 for the fan driver, 4 for the pod |
| 1+1 | Enclosures | Print from [mechanical](../mechanical) or buy a V-0 box |
| optional | 433 MHz FS1000A transmitter + RXB6 receiver | Only for 433 MHz remote fans |

## Enclosures

STL files are in [mechanical](../mechanical). Print the fan-driver box in a **flame-retardant** filament (UL 94 V-0 ABS or PC), not PLA or ordinary PETG. The boxes were generated from the board coordinates and have not been test-printed, so print one and check the fit before relying on it. To adjust them, edit and run [make_cases.py](../mechanical/make_cases.py).
