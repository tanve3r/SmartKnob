#*******************************************************************************
#  PROJECT          SmartKnob
#  COMP_ABBREV      (HWT) Hardware Tools
#  AUTHOR           Tanveer
#*******************************************************************************
#  Description      Hardware Tools script
#*******************************************************************************

"""Single source of truth for both PCBs: parts, nets, placement and BOM data.

Placement is in mm from the board's top-left corner; rotation is KiCad degrees.
A pin that is not listed is left unconnected.
"""


class Part:
    def __init__(self, ref, value, symbol, footprint, at, pins, mpn="", note="", section="", fit=True, pads=None):
        self.ref = ref
        self.value = value
        self.symbol = symbol
        self.footprint = footprint
        self.at = at
        self.pins = {str(k): v for k, v in pins.items()}
        self.mpn = mpn
        self.note = note
        self.section = section
        self.fit = fit
        # Optional {pad number: [(x, y), ...]} overrides in footprint coordinates.
        self.pads = pads or {}


R0805 = "Resistor_SMD:R_0805_2012Metric"
R1206 = "Resistor_SMD:R_1206_3216Metric"
C0805 = "Capacitor_SMD:C_0805_2012Metric"
AXIAL_2W = "Resistor_THT:R_Axial_DIN0414_L11.9mm_D4.5mm_P15.24mm_Horizontal"
TERM3 = "TerminalBlock_MetzConnect:TerminalBlock_MetzConnect_Type171_RT13703HBWC_1x03_P7.50mm_Horizontal"
RELAY = "Relay_THT:Relay_SPST_Omron_G5NB"
HDR3 = "Connector_PinHeader_2.54mm:PinHeader_1x03_P2.54mm_Vertical"
HDR4 = "Connector_PinHeader_2.54mm:PinHeader_1x04_P2.54mm_Vertical"


def R(ref, value, a, b, at, fp=R0805, **kw):
    return Part(ref, value, "Device:R", fp, at, {1: a, 2: b}, **kw)


def C(ref, value, a, b, at, fp=C0805, **kw):
    return Part(ref, value, "Device:C", fp, at, {1: a, 2: b}, **kw)


def _relay(ref, y, contact_in, contact_out, drive):
    return Part(ref, "G5NB-1A-E 12VDC", "Relay:Relay_SPST-NO", RELAY, (52.5, y, 180),
                {"A1": "+12V", "A2": drive, "13": contact_in, "14": contact_out},
                mpn="Omron G5NB-1A-E DC12", note="5 A 250 VAC, 4 kV coil-contact", section="Speed relays")


MAINS_NETS = ["L_IN", "L_F", "N", "FAN", "CAP_A", "CAP_B", "K1_OUT", "K2_OUT"]

FAN_DRIVER = {
    "name": "fan-driver",
    "title": "Smart Knob - Fan Driver (230 VAC)",
    "size": (70.0, 56.0),
    "slots": [],
    "holes": [(67.0, 3.0), (67.0, 53.0)],
    "mains_nets": MAINS_NETS,
    "power_nets": {},
    "track": {"default": 0.4, "mains": 1.5},
    "clearance": 0.25,
    "grid": 0.2,
    "zones": [],
    "pwr_flags": ["L_F", "N"],
    "silk": [
        (5.5, 1.0, "L  N  FAN", 1.0),
        (5.5, 53.5, "CAP A B COM", 1.0),
        (23.0, 54.0, "DANGER 230V", 1.2),
        (64.0, 3.0, "GND", 0.8),
        (64.0, 20.5, "+12V", 0.8),
        (65.0, 25.0, "PORT.A", 0.8),
        (63.0, 45.0, "PORT.B", 0.8),
    ],
    "parts": [
        Part("J1", "MAINS L / N / FAN", "Connector:Screw_Terminal_01x03", TERM3, (5.73, 6.0, 270),
             {1: "L_IN", 2: "N", 3: "FAN"}, mpn="KF128-7.5-3P (7.5 mm screw terminal)", section="Mains input"),
        Part("J2", "CAPACITOR A / B / COM", "Connector:Screw_Terminal_01x03", TERM3, (5.73, 31.0, 270),
             {1: "CAP_A", 2: "CAP_B", 3: "FAN"}, mpn="KF128-7.5-3P (7.5 mm screw terminal)",
             note="External fan regulator capacitor block 2.2uF + 3.3uF 400 VAC", section="Capacitor speed steps"),
        Part("F1", "T1A 250V", "Device:Fuse", "Fuse:Fuse_Littelfuse_395Series", (14.5, 5.0, 270),
             {1: "L_IN", 2: "L_F"}, mpn="Littelfuse 395 series (TE5), 1 A time-lag, 250 V", section="Mains input"),
        Part("RV1", "10D471K", "Device:Varistor", "Varistor:RV_Disc_D12mm_W4.2mm_P7.5mm", (17.0, 15.5, 270),
             {1: "L_F", 2: "N"}, mpn="10D471K (300 VAC MOV)", section="Mains input"),
        Part("PS1", "IRM-03-12", "Converter_ACDC:IRM-03-12",
             "Converter_ACDC:Converter_ACDC_MeanWell_IRM-03-xx_THT",
             (24.0, 22.0, 90), {1: "L_F", 3: "N", 14: "GND", 16: "+12V"}, mpn="MEAN WELL IRM-03-12",
             note="Certified isolated 12 V 250 mA supply; do not substitute uncertified modules",
             section="Isolated 12 V supply"),
        _relay("K1", 34.0, "L_F", "K1_OUT", "DRV1"),
        _relay("K2", 43.5, "L_F", "K2_OUT", "DRV2"),
        _relay("K3", 53.0, "L_F", "FAN", "DRV3"),
        R("R1", "10R 2W", "K1_OUT", "CAP_A", (30.5, 29.3, 180), AXIAL_2W,
          mpn="10R 2W fusible wirewound", note="Surge limit", section="Capacitor speed steps"),
        R("R2", "10R 2W", "K2_OUT", "CAP_B", (30.5, 35.5, 180), AXIAL_2W,
          mpn="10R 2W fusible wirewound", note="Surge limit", section="Capacitor speed steps"),
        R("R3", "220k 1W", "CAP_A", "FAN", (15.0, 42.0, 0), AXIAL_2W,
          mpn="220k 1W metal film, rated 500 V or more", note="Capacitor bleeder", section="Capacitor speed steps"),
        R("R4", "220k 1W", "CAP_B", "FAN", (15.0, 49.0, 0), AXIAL_2W,
          mpn="220k 1W metal film, rated 500 V or more", note="Capacitor bleeder", section="Capacitor speed steps"),
        Part("U1", "ULN2003A", "Transistor_Array:ULN2003A", "Package_SO:SOIC-16_3.9x9.9mm_P1.27mm",
             (60.0, 38.0, 180),
             {1: "CTRL1", 2: "CTRL2", 3: "CTRL3", 4: "GND", 5: "GND", 6: "GND", 7: "GND", 8: "GND", 9: "+12V",
              16: "DRV1", 15: "DRV2", 14: "DRV3"},
             mpn="ULN2003ADR", note="Relay driver with flyback diodes", section="Relay driver"),
        Part("C1", "100uF 25V", "Device:C_Polarized", "Capacitor_THT:CP_Radial_D6.3mm_P2.50mm", (58.5, 49.5, 0),
             {1: "+12V", 2: "GND"}, mpn="100uF 25V 105C electrolytic", section="Isolated 12 V supply"),
        C("C2", "100nF 50V", "+12V", "GND", (60.0, 30.0, 0), mpn="100nF 50V X7R 0805", section="Relay driver"),
        Part("J3", "12V to Dial", "Connector:Screw_Terminal_01x02",
             "TerminalBlock_Phoenix:TerminalBlock_Phoenix_MKDS-1,5-2-5.08_1x02_P5.08mm_Horizontal",
             (64.0, 14.0, 90), {1: "+12V", 2: "GND"}, mpn="KF301-5.0 2P screw terminal, 5.08 mm",
             note="To Dial rear 6-36 V terminal", section="To M5Stack Dial"),
        Part("J4", "Dial PORT.A", "Connector_Generic:Conn_01x04", HDR4, (67.0, 28.0, 0),
             {1: "GND", 3: "CTRL1", 4: "CTRL2"}, mpn="1x4 2.54 mm pin header",
             note="1=GND(black) 2=NC(red) 3=G13(yellow) 4=G15(white)", section="To M5Stack Dial"),
        Part("J5", "Dial PORT.B", "Connector_Generic:Conn_01x04", HDR4, (67.0, 40.0, 0),
             {1: "GND", 4: "CTRL3"}, mpn="1x4 2.54 mm pin header",
             note="1=GND(black) 2=NC(red) 3=G2(yellow) 4=G1(white)", section="To M5Stack Dial"),
    ],
}

USB_PINS = {"A1": "GND", "A12": "GND", "B1": "GND", "B12": "GND", "SH": "GND",
            "A4": "+5V", "A9": "+5V", "B4": "+5V", "B9": "+5V",
            "A5": "CC1", "B5": "CC2", "A6": "USB_DP", "B6": "USB_DP", "A7": "USB_DM", "B7": "USB_DM"}

ROOM_POD = {
    "name": "room-pod",
    "title": "Smart Knob - Room Pod (CO2, temperature, IR/RF)",
    "size": (68.0, 48.0),
    "slots": [(18.0, 16.0, 19.5, 36.0)],
    "holes": [(3.0, 3.0), (3.0, 45.0), (65.0, 45.0), (65.0, 3.0)],
    "mains_nets": [],
    "power_nets": {"+5V": 0.5, "+3V3": 0.4, "GND": 0.3, "IR_A1": 0.5, "IR_A2": 0.5, "IR_K": 0.6},
    "track": {"default": 0.2, "mains": 0.2},
    "clearance": 0.15,
    "grid": 0.1,
    "zones": ["GND"],
    "pwr_flags": ["+5V", "GND", "IR_VS"],
    "silk": [
        (9.0, 16.0, "CO2", 1.2),
        (9.0, 43.5, "TEMP / RH", 1.0),
        (32.0, 25.0, "SmartKnob Room Pod", 1.0),
    ],
    "parts": [
        Part("U1", "ESP32-C3-WROOM-02", "RF_Module:ESP32-C3-WROOM-02", "RF_Module:ESP32-C3-WROOM-02",
             (32.0, 10.0, 0),
             {1: "+3V3", 2: "EN", 3: "SDA", 4: "SCL", 5: "IR_TX", 6: "IR_RX", 7: "IO8", 8: "BOOT", 9: "GND",
              10: "RF_TX", 13: "USB_DM", 14: "USB_DP", 15: "RF_RX", 16: "IO2", 17: "LED_R", 18: "LED_G",
              19: "GND"},
             mpn="ESP32-C3-WROOM-02-N4", section="Microcontroller"),
        C("C3", "100nF", "+3V3", "GND", (20.6, 5.5, 90), mpn="100nF 50V X7R 0805", section="Microcontroller"),
        C("C5", "10uF", "+3V3", "GND", (20.6, 9.5, 90), mpn="10uF 16V X5R 0805", section="Microcontroller"),
        R("R3", "10k", "+3V3", "EN", (20.6, 13.5, 90), mpn="10k 1% 0805", section="Microcontroller"),
        C("C4", "1uF", "EN", "GND", (17.8, 13.5, 90), mpn="1uF 25V X7R 0805", section="Microcontroller"),
        R("R13", "10k", "+3V3", "IO8", (21.0, 17.5, 90), mpn="10k 1% 0805", section="Microcontroller"),
        R("R14", "10k", "+3V3", "IO2", (43.5, 14.0, 90), mpn="10k 1% 0805", section="Microcontroller"),
        Part("SW1", "RESET", "Switch:SW_Push", "Button_Switch_SMD:SW_SPST_B3U-1000P", (46.0, 44.0, 0),
             {1: "EN", 2: "GND"}, mpn="Omron B3U-1000P", section="Microcontroller"),
        Part("SW2", "BOOT / PAIR", "Switch:SW_Push", "Button_Switch_SMD:SW_SPST_B3U-1000P", (54.0, 44.0, 0),
             {1: "BOOT", 2: "GND"}, mpn="Omron B3U-1000P", section="Microcontroller"),

        Part("J1", "USB-C 5V", "Connector:USB_C_Receptacle_USB2.0_16P",
             "Connector_USB:USB_C_Receptacle_HRO_TYPE-C-31-M-12", (32.0, 44.0, 0), USB_PINS,
             mpn="HRO TYPE-C-31-M-12", section="USB power and programming"),
        R("R1", "5.1k", "CC1", "GND", (38.5, 40.0, 90), mpn="5.1k 1% 0805", section="USB power and programming"),
        R("R2", "5.1k", "CC2", "GND", (25.5, 40.0, 90), mpn="5.1k 1% 0805", section="USB power and programming"),
        Part("U4", "USBLC6-2SC6", "Power_Protection:USBLC6-2SC6", "Package_TO_SOT_SMD:SOT-23-6", (32.0, 34.0, 90),
             {1: "USB_DM", 2: "GND", 3: "USB_DP", 4: "USB_DP", 5: "+5V", 6: "USB_DM"},
             mpn="STMicroelectronics USBLC6-2SC6", section="USB power and programming"),
        Part("U2", "AP2112K-3.3", "Regulator_Linear:AP2112K-3.3", "Package_TO_SOT_SMD:SOT-23-5",
             (43.0, 34.0, 0), {1: "+5V", 2: "GND", 3: "+5V", 5: "+3V3"}, mpn="Diodes AP2112K-3.3TRG1",
             section="3.3 V regulator"),
        C("C1", "10uF", "+5V", "GND", (43.0, 38.0, 0), mpn="10uF 16V X5R 0805", section="3.3 V regulator"),
        C("C2", "10uF", "+3V3", "GND", (43.0, 30.0, 0), mpn="10uF 16V X5R 0805", section="3.3 V regulator"),

        Part("U3", "SCD41", "Sensor_Gas:SCD41-D-R2",
             "Sensor:Sensirion_SCD4x-1EP_10.1x10.1mm_P1.25mm_EP4.8x4.8mm",
             (9.0, 25.0, 0), {6: "GND", 7: "+3V3", 9: "SCL", 10: "SDA", 19: "+3V3", 20: "GND", 21: "GND"},
             mpn="Sensirion SCD41-D-R2", note="True CO2 sensor; do not cover or wash", section="Sensors"),
        C("C6", "100nF", "+3V3", "GND", (7.0, 33.5, 0), mpn="100nF 50V X7R 0805", section="Sensors"),
        C("C7", "10uF", "+3V3", "GND", (11.5, 33.5, 0), mpn="10uF 16V X5R 0805", section="Sensors"),
        Part("U5", "SHT40", "Sensor_Humidity:SHT4x",
             "Sensor_Humidity:Sensirion_DFN-4_1.5x1.5mm_P0.8mm_SHT4x_NoCentralPad", (8.0, 39.5, 0),
             {1: "SDA", 2: "SCL", 3: "+3V3", 4: "GND"}, mpn="Sensirion SHT40-AD1B-R2", section="Sensors"),
        C("C8", "100nF", "+3V3", "GND", (11.5, 39.5, 90), mpn="100nF 50V X7R 0805", section="Sensors"),
        R("R4", "4.7k", "+3V3", "SDA", (16.0, 40.0, 90), mpn="4.7k 1% 0805", section="Sensors"),
        R("R5", "4.7k", "+3V3", "SCL", (18.5, 40.0, 90), mpn="4.7k 1% 0805", section="Sensors"),

        Part("D1", "TSAL6200", "LED:IR204A", "LED_THT:LED_D5.0mm_Horizontal_O1.27mm_Z3.0mm_IRGrey",
             (51.5, 8.0, 180), {1: "IR_K", 2: "IR_A1"}, mpn="Vishay TSAL6200",
             note="Points up, towards the ceiling fan", section="Infrared"),
        Part("D2", "TSAL6200", "LED:IR204A", "LED_THT:LED_D5.0mm_IRGrey", (57.5, 8.5, 0),
             {1: "IR_K", 2: "IR_A2"}, mpn="Vishay TSAL6200", note="Points into the room", section="Infrared"),
        R("R8", "47R", "+5V", "IR_A1", (50.0, 13.0, 90), R1206, mpn="47R 1% 1206 0.25W", section="Infrared"),
        R("R9", "47R", "+5V", "IR_A2", (64.0, 14.5, 90), R1206, mpn="47R 1% 1206 0.25W", section="Infrared"),
        Part("Q1", "AO3400A", "Transistor_FET:AO3400A", "Package_TO_SOT_SMD:SOT-23", (55.5, 15.0, 0),
             {1: "IR_G", 2: "GND", 3: "IR_K"}, mpn="AOS AO3400A", section="Infrared"),
        R("R6", "100R", "IR_TX", "IR_G", (50.5, 18.5, 0), mpn="100R 1% 0805", section="Infrared"),
        R("R7", "10k", "IR_G", "GND", (55.5, 19.0, 0), mpn="10k 1% 0805", section="Infrared"),
        Part("C10", "100uF 16V", "Device:C_Polarized", "Capacitor_THT:CP_Radial_D6.3mm_P2.50mm",
             (60.0, 20.5, 0), {1: "+5V", 2: "GND"}, mpn="100uF 16V low-ESR electrolytic", section="Infrared"),
        Part("U6", "TSOP38238", "Interface_Optical:TSOP382xx", "OptoDevice:Vishay_MOLD-3Pin", (52.0, 26.0, 0),
             {1: "IR_RX", 2: "GND", 3: "IR_VS"}, mpn="Vishay TSOP38238", note="Used to learn remotes",
             section="Infrared"),
        R("R10", "100R", "+3V3", "IR_VS", (49.0, 31.0, 0), mpn="100R 1% 0805", section="Infrared"),
        C("C9", "4.7uF", "IR_VS", "GND", (54.0, 32.0, 0), mpn="4.7uF 16V X5R 0805", section="Infrared"),

        Part("J2", "433MHz TX", "Connector_Generic:Conn_01x03", HDR3, (60.5, 27.0, 0),
             {1: "+5V", 2: "RF_TX", 3: "GND"}, mpn="1x3 2.54 mm header", note="Optional FS1000A-type module",
             section="Optional 433 MHz", fit=False),
        Part("J3", "433MHz RX", "Connector_Generic:Conn_01x03", HDR3, (64.5, 27.0, 0),
             {1: "+3V3", 2: "RF_RX", 3: "GND"}, mpn="1x3 2.54 mm header", note="Optional RXB6-type module",
             section="Optional 433 MHz", fit=False),

        Part("D3", "GREEN", "Device:LED", "LED_SMD:LED_0805_2012Metric", (60.0, 39.0, 0),
             {1: "GND", 2: "LEDG_A"}, mpn="0805 green LED", section="Status LEDs"),
        Part("D4", "RED", "Device:LED", "LED_SMD:LED_0805_2012Metric", (64.5, 39.0, 0),
             {1: "GND", 2: "LEDR_A"}, mpn="0805 red LED", section="Status LEDs"),
        R("R11", "1k", "LED_G", "LEDG_A", (55.0, 39.0, 0), mpn="1k 1% 0805", section="Status LEDs"),
        R("R12", "1k", "LED_R", "LEDR_A", (50.0, 39.0, 0), mpn="1k 1% 0805", section="Status LEDs"),
    ],
}

BOARDS = [FAN_DRIVER, ROOM_POD]
