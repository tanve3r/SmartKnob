#*******************************************************************************
#  PROJECT          SmartKnob
#  COMP_ABBREV      (HWT) Hardware Tools
#  AUTHOR           Tanveer
#*******************************************************************************
#  Description      Hardware Tools script
#*******************************************************************************

"""Prototype boards built from the parts already in stock (see INVENTORY.md).

    python hardware/tools/build.py --design prototype/design.py

motherboard - low voltage only: ESP32-S3-DevKitC-1 and sensor modules.
mains-test  - HLK-5M03, zero-cross detector and TRIAC; connects with one 4-pin JST cable.
"""
import os

from design import Part, R, C  # helpers from hardware/tools/design.py

OUTPUT_DIR = os.path.dirname(os.path.abspath(__file__))

AXIAL = "Resistor_THT:R_Axial_DIN0207_L6.3mm_D2.5mm_P10.16mm_Horizontal"
AXIAL_1W = "Resistor_THT:R_Axial_DIN0411_L9.9mm_D3.6mm_P12.70mm_Horizontal"
DISC = "Capacitor_THT:C_Disc_D5.0mm_W2.5mm_P5.00mm"
X2 = "Capacitor_THT:C_Rect_L18.0mm_W7.0mm_P15.00mm_FKS3_FKP3"
LED = "LED_THT:LED_D5.0mm"
TERM3 = "TerminalBlock_Phoenix:TerminalBlock_Phoenix_MKDS-1,5-3-5.08_1x03_P5.08mm_Horizontal"


def socket(ref, value, n, at, pins, **kw):
    return Part(ref, value, "Connector_Generic:Conn_01x%02d" % n,
                "Connector_PinSocket_2.54mm:PinSocket_1x%02d_P2.54mm_Vertical" % n, at, pins,
                mpn="1x%d female header, cut from your strips" % n, **kw)


def header(ref, value, n, at, pins, **kw):
    return Part(ref, value, "Connector_Generic:Conn_01x%02d" % n,
                "Connector_PinHeader_2.54mm:PinHeader_1x%02d_P2.54mm_Vertical" % n, at, pins,
                mpn="1x%d male header" % n, **kw)


def jst(ref, value, n, at, pins, **kw):
    return Part(ref, value, "Connector_Generic:Conn_01x%02d" % n,
                "Connector_JST:JST_XH_B%dB-XH-A_1x%02d_P2.50mm_Vertical" % (n, n), at, pins,
                mpn="JST-XH %d-pin socket + cable (in stock)" % n, **kw)


def resistor(ref, value, a, b, at, fp=AXIAL, **kw):
    return R(ref, value, a, b, at, fp, mpn=kw.pop("mpn", value + " (in stock)"), **kw)


def led(ref, colour, anode, at, **kw):
    return Part(ref, colour, "Device:LED", LED, at, {1: "GND", 2: anode}, mpn="5 mm %s LED (in stock)" % colour,
                **kw)


# ----------------------------------------------------------------- motherboard

J1_PINS = {1: "+3V3", 2: "+3V3", 4: "ENC_A", 5: "ENC_B", 6: "ENC_SW", 7: "BTN", 8: "DQ", 9: "IR_RX",
           10: "IR_TX", 11: "BUZ", 12: "SDA", 15: "SCL", 16: "LED_G", 17: "LED_O", 18: "LED_R", 19: "LED_W",
           20: "TRIAC", 21: "+5V", 22: "GND"}
J3_PINS = {1: "GND", 2: "TXD", 3: "RXD", 4: "RF_RX", 5: "RF_TX", 6: "RLY4", 7: "RLY3", 8: "RLY2", 9: "RLY1",
           10: "IO38", 17: "IO47", 18: "ZC", 21: "GND", 22: "GND"}
J1_NAMES = "3V3 3V3 RST 4 5 6 7 15 16 17 18 8 3 46 9 10 11 12 13 14 5V GND".split()
J3_NAMES = "GND TX RX 1 2 42 41 40 39 38 37 36 35 0 45 48 47 21 20 19 GND GND".split()

_pin_labels = []
for i, name in enumerate(J1_NAMES):
    _pin_labels.append((27.2, 17.78 + i * 2.54, name, 0.8))
for i, name in enumerate(J3_NAMES):
    _pin_labels.append((56.8, 17.78 + i * 2.54, name, 0.8))

MOTHERBOARD = {
    "name": "motherboard",
    "title": "SmartKnob prototype motherboard",
    "size": (160.0, 110.0),
    "paper": "A2",
    "fit_sheet": True,
    "slots": [],
    "holes": [(4, 4), (156, 4), (4, 106), (156, 106)],
    "hole": ("MountingHole_3.2mm_M3", 3.3),
    "mains_nets": [],
    "power_nets": {"+5V": 0.8, "+3V3": 0.6, "GND": 0.3, "HLK_3V3": 0.6},
    "track": {"default": 0.3, "mains": 0.3},
    "clearance": 0.2,
    "grid": 0.254,
    "via": (0.8, 0.4),
    "narrow": 0.25,
    "zones": ["GND"],
    "pwr_flags": ["+5V", "+3V3", "GND", "IR_VS"],
    "outlines": [
        (28.5, 7.0, 55.3, 76.0),      # DevKitC-1
        (60.3, 6.0, 87.3, 34.0),      # OLED in socket A
        (90.3, 6.0, 117.3, 34.0),     # OLED in socket B
        (63.0, 39.0, 85.0, 78.0),     # DS3231
    ],
    "silk": _pin_labels + [
        (41.9, 9.5, "ESP32-S3-DevKitC-1", 1.2),
        (41.9, 12.0, "antenna this end", 0.9),
        (41.9, 74.0, "USB this end", 0.9),
        (73.8, 4.0, "OLED A: GND VCC SCL SDA", 0.9),
        (103.8, 4.0, "OLED B: VCC GND SCL SDA", 0.9),
        (128.8, 4.0, "BME: GND 3V3 SDA SCL", 0.9),
        (145.8, 25.5, "G V DA CL", 0.9),
        (74.4, 37.0, "RTC: 32K SQW SCL SDA VCC GND", 0.8),
        (95.8, 49.5, "G V DA CL", 0.9),
        (113.8, 37.0, "CO2: VCC GND SCL SDA", 0.9),
        (111.8, 75.5, "G V DA CL", 0.9),
        (138.5, 37.0, "TEMP: S V G", 0.9),
        (138.5, 75.5, "G V S", 0.9),
        (96.5, 77.5, "IR TX: S V G", 0.9),
        (96.5, 107.0, "G V S", 0.9),
        (112.5, 79.0, "IR RX", 0.9),
        (131.0, 97.0, "KNOB", 1.0),
        (131.0, 108.0, "GND + SW DT CLK", 0.8),
        (145.0, 106.0, "BTN", 0.9),
        (11.7, 97.0, "BUZZER", 0.9),
        (33.3, 108.0, "AIR OK", 0.8),
        (41.3, 108.0, "STUFFY", 0.8),
        (49.8, 108.0, "OPEN WIN", 0.8),
        (58.3, 108.0, "STATUS", 0.8),
        (66.3, 108.0, "3V3", 0.8),
        (11.0, 9.0, "RELAYS", 0.9),
        (11.0, 28.0, "G 1 2 3 4 5V", 0.8),
        (10.8, 38.5, "TO MAINS BOARD", 0.8),
        (21.0, 27.0, "HLK PWR", 0.8),
        (6.0, 58.0, "RF TX", 0.8),
        (14.0, 58.0, "RF RX", 0.8),
        (22.0, 41.0, "SPARE", 0.8),
        (100.0, 58.0, "SmartKnob prototype", 1.2),
    ],
    "parts": [
        socket("J1", "DevKitC-1 left (J1)", 22, (30.48, 17.78, 0), J1_PINS, section="ESP32-S3-DevKitC-1"),
        socket("J3", "DevKitC-1 right (J3)", 22, (53.34, 17.78, 0), J3_PINS, section="ESP32-S3-DevKitC-1"),

        C("C1", "10uF", "+3V3", "GND", (20.0, 14.0, 0), "Capacitor_THT:CP_Radial_D6.3mm_P2.50mm",
          mpn="10uF 100V electrolytic (in stock)", section="Power"),
        C("C2", "100nF", "+3V3", "GND", (18.0, 22.0, 0), DISC, mpn="100nF disc (in stock)", section="Power"),
        header("JP1", "HLK 3V3 link", 2, (21.0, 30.0, 0), {1: "HLK_3V3", 2: "+3V3"}, section="Power",
               note="Fit only when powered from the mains board; never with USB connected"),
        led("D5", "green", "LEDP_A", (65.0, 102.0, 0), section="Power"),
        resistor("R14", "330R", "LEDP_A", "+3V3", (66.27, 94.0, 90), section="Power"),

        socket("J10", "OLED socket A", 4, (70.0, 9.0, 90), {1: "GND", 2: "+3V3", 3: "SCL", 4: "SDA"},
               section="Display", note="Use if your OLED reads GND VCC SCL SDA"),
        socket("J11", "OLED socket B", 4, (100.0, 9.0, 90), {1: "+3V3", 2: "GND", 3: "SCL", 4: "SDA"},
               section="Display", note="Use if your OLED reads VCC GND SCL SDA"),

        socket("J12", "BME280 socket", 4, (125.0, 9.0, 90), {1: "GND", 2: "+3V3", 3: "SDA", 4: "SCL"},
               section="I2C sensors"),
        jst("J13", "BME280 cable", 4, (142.0, 20.0, 0), {1: "GND", 2: "+3V3", 3: "SDA", 4: "SCL"},
            section="I2C sensors"),
        socket("J14", "DS3231 socket", 6, (68.0, 42.0, 90), {3: "SCL", 4: "SDA", 5: "+3V3", 6: "GND"},
               section="I2C sensors"),
        jst("J15", "DS3231 cable", 4, (92.0, 44.0, 0), {1: "GND", 2: "+3V3", 3: "SDA", 4: "SCL"},
            section="I2C sensors"),
        socket("J16", "SCD41 socket", 4, (110.0, 42.0, 90), {1: "+3V3", 2: "GND", 3: "SCL", 4: "SDA"},
               section="I2C sensors"),
        jst("J17", "SCD41 cable", 4, (108.0, 70.0, 0), {1: "GND", 2: "+3V3", 3: "SDA", 4: "SCL"},
            section="I2C sensors"),
        resistor("R2", "4.7k", "+3V3", "SDA", (6.0, 62.0, 0), section="I2C sensors"),
        resistor("R3", "4.7k", "+3V3", "SCL", (6.0, 68.0, 0), section="I2C sensors"),

        socket("J18", "DS18B20 socket", 3, (136.0, 42.0, 90), {1: "DQ", 2: "+3V3", 3: "GND"},
               section="Temperature", note="Turn the module round if it reads G V S"),
        jst("J19", "DS18B20 cable", 3, (136.0, 70.0, 0), {1: "GND", 2: "+3V3", 3: "DQ"}, section="Temperature"),
        resistor("R4", "4.7k", "+3V3", "DQ", (134.0, 64.0, 0), section="Temperature"),

        socket("J20", "IR TX socket", 3, (94.0, 80.0, 90), {1: "IR_TX", 2: "+3V3", 3: "GND"},
               section="Infrared"),
        jst("J21", "IR TX cable", 3, (94.0, 102.0, 0), {1: "GND", 2: "+3V3", 3: "IR_TX"}, section="Infrared"),
        Part("U2", "TSOP38238", "Interface_Optical:TSOP382xx", "OptoDevice:Vishay_MOLD-3Pin", (110.0, 82.0, 0),
             {1: "IR_RX", 2: "GND", 3: "IR_VS"}, mpn="TSOP38238 (in stock)", section="Infrared"),
        resistor("R5", "220R", "+3V3", "IR_VS", (108.0, 92.0, 0), section="Infrared"),
        C("C3", "100nF", "IR_VS", "GND", (110.0, 98.0, 0), DISC, mpn="100nF disc (in stock)",
          section="Infrared"),

        Part("SW1", "EC11 encoder", "Device:RotaryEncoder_Switch",
             "Rotary_Encoder:RotaryEncoder_Alps_EC11E-Switch_Vertical_H20mm", (124.0, 84.0, 0),
             {"A": "ENC_A", "C": "GND", "B": "ENC_B", "S1": "ENC_SW", "S2": "GND"},
             mpn="EC11 rotary encoder with switch (BUY)", section="Knob and button"),
        header("J22", "KY-040 module", 5, (126.0, 101.0, 90),
               {1: "GND", 2: "+3V3", 3: "ENC_SW", 4: "ENC_B", 5: "ENC_A"}, section="Knob and button",
               note="Alternative to SW1"),
        resistor("R6", "10k", "+3V3", "ENC_A", (144.0, 80.0, 0), section="Knob and button"),
        resistor("R7", "10k", "+3V3", "ENC_B", (144.0, 86.0, 0), section="Knob and button"),
        resistor("R8", "10k", "+3V3", "ENC_SW", (144.0, 92.0, 0), section="Knob and button"),
        Part("SW2", "USER", "Switch:SW_Push", "Button_Switch_THT:SW_PUSH_6mm", (141.5, 98.0, 0),
             {1: "BTN", 2: "GND"}, mpn="6x6 mm tactile button (BUY)", section="Knob and button"),

        Part("BZ1", "5V active buzzer", "Device:Buzzer", "Buzzer_Beeper:Buzzer_12x9.5RM7.6", (8.0, 88.0, 0),
             {1: "+5V", 2: "BUZ_C"}, mpn="5V active buzzer (in stock)", section="Buzzer"),
        Part("Q1", "BC547", "Transistor_BJT:BC547", "Package_TO_SOT_THT:TO-92_Inline", (22.0, 88.0, 0),
             {1: "BUZ_C", 2: "BUZ_B", 3: "GND"}, mpn="BC547 (BUY)", note="Flat face as drawn",
             section="Buzzer"),
        resistor("R9", "1k", "BUZ", "BUZ_B", (16.0, 97.0, 0), section="Buzzer"),

        led("D1", "green", "LEDG_A", (32.0, 102.0, 0), section="Status LEDs"),
        led("D2", "orange", "LEDO_A", (40.0, 102.0, 0), section="Status LEDs"),
        led("D3", "red", "LEDR_A", (48.0, 102.0, 0), section="Status LEDs"),
        led("D4", "white", "LEDW_A", (57.0, 102.0, 0), section="Status LEDs"),
        resistor("R10", "330R", "LEDG_A", "LED_G", (33.27, 94.0, 90), section="Status LEDs"),
        resistor("R11", "330R", "LEDO_A", "LED_O", (41.27, 94.0, 90), section="Status LEDs"),
        resistor("R12", "330R", "LEDR_A", "LED_R", (49.27, 94.0, 90), section="Status LEDs"),
        resistor("R13", "330R", "LEDW_A", "LED_W", (58.27, 94.0, 90), section="Status LEDs"),

        header("J4", "4-channel relay module", 6, (5.0, 12.0, 0),
               {1: "GND", 2: "RLY1", 3: "RLY2", 4: "RLY3", 5: "RLY4", 6: "+5V"}, section="Relays and mains link"),
        jst("J5", "To mains board", 4, (7.0, 34.0, 0), {1: "GND", 2: "HLK_3V3", 3: "TRIAC", 4: "ZC"},
            section="Relays and mains link"),
        resistor("R1", "10k", "+3V3", "ZC", (6.0, 42.0, 0), section="Relays and mains link"),

        header("J6", "433 MHz TX", 3, (6.0, 50.0, 0), {1: "+5V", 2: "RF_TX", 3: "GND"},
               section="Spare and radio", fit=False),
        header("J7", "433 MHz RX", 3, (14.0, 50.0, 0), {1: "+3V3", 2: "RF_RX", 3: "GND"},
               section="Spare and radio", fit=False),
        header("J8", "Spare TX RX 38 47 3V3 GND", 6, (22.0, 44.0, 0),
               {1: "TXD", 2: "RXD", 3: "IO38", 4: "IO47", 5: "+3V3", 6: "GND"}, section="Spare and radio"),
    ],
}

# ----------------------------------------------------------------- mains test board

MAINS_NETS = ["L_IN", "L_F", "N", "FAN", "GATE", "G_MID", "MOC_OUT", "ZC_A", "ZC_K", "SNUB"]

MAINS_TEST = {
    "name": "mains-test",
    "title": "SmartKnob prototype mains board (230 VAC)",
    "size": (110.0, 85.0),
    "fit_sheet": True,
    "slots": [],
    "holes": [(4, 4), (106, 4), (4, 81), (106, 81)],
    "hole": ("MountingHole_3.2mm_M3", 3.3),
    "mains_nets": MAINS_NETS,
    # Unused pins that are electrically part of the mains side of their optocoupler.
    "nc_mains": [("U1", "5"), ("U2", "3"), ("J1", "2"), ("J2", "2")],
    # The H11AA1 LED pins sit 2.54 mm apart and differ by only about a volt.
    "mains_close": [("ZC_A", "ZC_K")],
    "power_nets": {"HLK_3V3": 0.8, "ZC_A": 0.8, "ZC_K": 0.8, "GATE": 0.8, "G_MID": 0.8, "MOC_OUT": 0.8,
                   "L_IN": 2.0, "L_F": 2.0, "FAN": 2.0, "N": 1.5},
    "track": {"default": 0.5, "mains": 1.0},
    "clearance": 0.3,
    "grid": 0.254,
    "narrow": 0.5,
    "zones": [],
    "pwr_flags": ["L_F", "N"],
    "silk": [
        (6.0, 34.0, "L  -  N", 1.0),
        (6.0, 72.5, "FAN - N", 1.0),
        (92.0, 57.0, "G 3V3 TRIAC ZC", 0.9),
        (40.0, 81.0, "DANGER 230V - ENCLOSE", 1.5),
        (85.0, 78.0, "LOW VOLTAGE", 1.2),
        (27.0, 3.0, "FUSE 5x20", 0.9),
    ],
    "parts": [
        Part("J1", "MAINS L - N", "Connector:Screw_Terminal_01x03", TERM3, (6.0, 18.0, 270),
             {1: "L_IN", 3: "N"}, mpn="KF301 3-pin 5.08 mm (in stock)", section="Mains input"),
        Part("F1", "2A fuse, PBF-4 holder", "Device:Fuse",
             "Fuse:Fuseholder_Cylinder-5x20mm_Schurter_0031_8201_Horizontal_Open", (18.0, 10.0, 0),
             {1: "L_IN", 2: "L_F"}, mpn="PBF-4 holder + 5x20 fuse (in stock)",
             note="Two hole positions for pad 2: 20 or 22.5 mm pitch", section="Mains input",
             pads={"2": [(22.5, 0.0), (20.0, 0.0)]}),
        Part("RV1", "14D471K", "Device:Varistor", "Varistor:RV_Disc_D15.5mm_W5mm_P7.5mm", (18.0, 20.0, 0),
             {1: "L_F", 2: "N"}, mpn="14D471K (in stock)", section="Mains input"),
        C("C1", "100nF X2", "L_F", "N", (32.0, 20.0, 0), X2, mpn="0.1uF 275V X2 (in stock)",
          section="Mains input", pads={"2": [(15.0, 0.0), (10.0, 0.0)]}),

        Part("PS1", "HLK-5M03", "Converter_ACDC:HLK-5M03", "Converter_ACDC:Converter_ACDC_Hi-Link_HLK-5Mxx",
             (58.0, 14.0, 0), {1: "L_F", 2: "N", 3: "GND", 4: "HLK_3V3"}, mpn="Hi-Link HLK-5M03 (in stock)",
             section="3.3 V supply"),
        C("C3", "470uF 10V", "HLK_3V3", "GND", (99.0, 24.0, 0), "Capacitor_THT:CP_Radial_D8.0mm_P3.50mm",
          mpn="470uF 10V (in stock)", section="3.3 V supply"),
        C("C4", "100nF", "HLK_3V3", "GND", (99.0, 14.0, 0), DISC, mpn="100nF disc (in stock)",
          section="3.3 V supply"),

        resistor("R1", "33k 1W", "L_F", "ZC_A", (40.0, 34.0, 0), AXIAL_1W, section="Zero cross"),
        resistor("R2", "33k 1W", "N", "ZC_K", (40.0, 44.0, 0), AXIAL_1W, section="Zero cross"),
        Part("U2", "H11AA1", "Isolator:H11AA1", "Package_DIP:DIP-6_W10.16mm", (55.84, 38.0, 0),
             {1: "ZC_A", 2: "ZC_K", 4: "GND", 5: "ZC"}, mpn="H11AA1 (in stock)",
             note="Bend the legs out to 10.16 mm", section="Zero cross"),

        resistor("R3", "220R 0.5W", "TRIAC", "LED_A", (70.0, 62.0, 0), section="TRIAC"),
        resistor("R4", "10k", "TRIAC", "GND", (70.0, 68.0, 0), section="TRIAC"),
        Part("U1", "MOC3023", "Relay_SolidState:MOC3023M", "Package_DIP:DIP-6_W10.16mm", (66.0, 64.0, 180),
             {1: "LED_A", 2: "GND", 4: "GATE", 6: "MOC_OUT"}, mpn="MOC3023 (in stock)",
             note="Bend the legs out to 10.16 mm", section="TRIAC"),
        resistor("R5", "180R 1W", "L_F", "G_MID", (40.0, 68.0, 0), AXIAL_1W, section="TRIAC"),
        resistor("R6", "180R 1W", "G_MID", "MOC_OUT", (40.0, 74.0, 0), AXIAL_1W, section="TRIAC"),
        resistor("R7", "1k", "FAN", "GATE", (22.0, 68.0, 0), section="TRIAC"),
        Part("Q1", "BTA16-600BW", "Triac_Thyristor:BTA16-600BW", "Package_TO_SOT_THT:TO-220-3_Vertical",
             (22.0, 60.0, 0), {1: "FAN", 2: "L_F", 3: "GATE"}, mpn="BTA16-600BW (in stock)",
             note="Bend the outer legs out to 5.08 mm pitch", section="TRIAC",
             pads={"2": [(5.08, 0.0)], "3": [(10.16, 0.0)]}),
        resistor("R8", "39R 1W", "L_F", "SNUB", (20.0, 44.0, 0), AXIAL_1W, section="TRIAC"),
        C("C2", "100nF X2", "SNUB", "FAN", (20.0, 50.0, 0), X2, mpn="0.1uF 275V X2 (in stock)",
          section="TRIAC", pads={"2": [(15.0, 0.0), (10.0, 0.0)]}),

        Part("J2", "FAN - N", "Connector:Screw_Terminal_01x03", TERM3, (6.0, 56.0, 270),
             {1: "FAN", 3: "N"}, mpn="KF301 3-pin 5.08 mm (in stock)", section="Outputs"),
        jst("J3", "To motherboard", 4, (102.0, 44.0, 270), {1: "GND", 2: "HLK_3V3", 3: "TRIAC", 4: "ZC"},
            section="Outputs"),
    ],
}

BOARDS = [MOTHERBOARD, MAINS_TEST]
