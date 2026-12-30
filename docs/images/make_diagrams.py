#*******************************************************************************
#  PROJECT          SmartKnob
#  COMP_ABBREV      (DGM) Diagram Tools
#  AUTHOR           Tanveer
#*******************************************************************************
#  Description      Diagram Tools script
#*******************************************************************************

"""Block diagrams as SVG and PNG, plus renders of the printable cases, written into the
`prototype` and `final` folders next to this script.

    pip install pymupdf matplotlib
    python docs/images/make_diagrams.py
"""
import os
import struct
from xml.sax.saxutils import escape

import pymupdf

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))

COLOURS = {"mains": ("#fde2e2", "#c0392b"), "brain": ("#dbeafe", "#1d4ed8"), "sense": ("#dcfce7", "#15803d"),
           "out": ("#fef3c7", "#b45309"), "phone": ("#ede9fe", "#6d28d9"), "plain": ("#f3f4f6", "#4b5563")}


class Diagram:
    def __init__(self, width, height, title):
        self.w, self.h = width, height
        self.items = ['<rect width="100%" height="100%" fill="white"/>']
        self.text(width / 2, 34, title, 22, bold=True)

    def text(self, x, y, s, size=13, bold=False, colour="#111827", anchor="middle"):
        weight = "bold" if bold else "normal"
        self.items.append('<text x="%g" y="%g" font-family="Helvetica" font-size="%g" font-weight="%s" '
                          'fill="%s" text-anchor="%s">%s</text>' % (x, y, size, weight, colour, anchor, escape(s)))

    def box(self, x, y, w, h, title, lines=(), kind="plain"):
        fill, stroke = COLOURS[kind]
        self.items.append('<rect x="%g" y="%g" width="%g" height="%g" rx="10" fill="%s" stroke="%s" '
                          'stroke-width="2"/>' % (x, y, w, h, fill, stroke))
        top = y + h / 2 - (len(lines) * 16) / 2 + 5
        self.text(x + w / 2, top, title, 15, bold=True)
        for i, line in enumerate(lines):
            self.text(x + w / 2, top + 18 + i * 16, line, 12)

    def frame(self, x, y, w, h, label):
        self.items.append('<rect x="%g" y="%g" width="%g" height="%g" rx="14" fill="none" stroke="#9ca3af" '
                          'stroke-width="1.5" stroke-dasharray="8 6"/>' % (x, y, w, h))
        self.text(x + 14, y + 20, label, 13, bold=True, colour="#6b7280", anchor="start")

    def arrow(self, points, label="", at=None, dashed=False, colour="#374151", both=False):
        path = "M " + " L ".join("%g %g" % p for p in points)
        dash = ' stroke-dasharray="7 5"' if dashed else ""
        self.items.append('<path d="%s" fill="none" stroke="%s" stroke-width="2"%s/>' % (path, colour, dash))
        ends = [(points[-2], points[-1])] + ([(points[1], points[0])] if both else [])
        for (ax, ay), (bx, by) in ends:
            length = ((bx - ax) ** 2 + (by - ay) ** 2) ** 0.5
            ux, uy = (bx - ax) / length, (by - ay) / length
            self.items.append('<polygon points="%g,%g %g,%g %g,%g" fill="%s"/>' % (
                bx, by, bx - 11 * ux - 5 * uy, by - 11 * uy + 5 * ux, bx - 11 * ux + 5 * uy,
                by - 11 * uy - 5 * ux, colour))
        if label:
            x, y = at or ((points[0][0] + points[-1][0]) / 2, (points[0][1] + points[-1][1]) / 2 - 6)
            self.text(x, y, label, 11, colour=colour)

    def save(self, name):
        svg = ('<svg xmlns="http://www.w3.org/2000/svg" width="%d" height="%d" viewBox="0 0 %d %d">%s</svg>'
               % (self.w, self.h, self.w, self.h, "".join(self.items)))
        path = os.path.join(HERE, name + ".svg")
        with open(path, "w", encoding="utf-8") as f:
            f.write(svg)
        with pymupdf.open(path) as doc:
            doc[0].get_pixmap(matrix=pymupdf.Matrix(1.8, 1.8)).save(os.path.join(HERE, name + ".png"))


def final_product():
    d = Diagram(1100, 620, "Final product")
    d.frame(30, 60, 640, 400, "Switch box")
    d.frame(720, 60, 350, 400, "On the wall")
    d.box(60, 110, 150, 80, "230 V supply", ["L and N"], "mains")
    d.box(60, 290, 150, 80, "Ceiling fan", ["induction or BLDC"], "out")
    d.box(280, 110, 180, 260, "Fan-driver PCB", ["fuse, varistor", "IRM-03-12 supply", "3 relays +",
                                                 "capacitor steps", "(relays not needed", "for BLDC fans)"], "mains")
    d.box(510, 150, 140, 180, "M5Stack Dial", ["round screen", "rotary ring", "ESP32-S3", "Wi-Fi + BLE"], "brain")
    d.box(760, 110, 270, 170, "Room pod (ESP32-C3)", ["SCD41: CO2", "SHT40: temp + humidity",
                                                      "IR LEDs + receiver", "433 MHz (optional)"], "sense")
    d.box(760, 340, 270, 90, "Fan's IR / RF receiver", ["BLDC fans, e.g. Atomberg"], "out")
    d.box(330, 500, 200, 80, "Wi-Fi router", ["MQTT, Home Assistant"], "plain")
    d.box(600, 500, 160, 80, "Phone", ["web page"], "phone")
    d.box(800, 490, 230, 100, "Laptop app", ["SmartKnob Studio", "setup, schedules,", "updates knob + pod"],
          "phone")
    d.arrow([(210, 150), (280, 150)], "L, N", colour="#c0392b")
    d.arrow([(280, 330), (210, 330)], "fan live", colour="#c0392b")
    d.arrow([(460, 200), (510, 200)], "12 V")
    d.arrow([(510, 280), (460, 280)], "3 GPIO")
    d.arrow([(650, 195), (760, 195)], "ESP-NOW", dashed=True, both=True)
    d.arrow([(895, 280), (895, 340)], "IR", at=(915, 314), dashed=True)
    d.arrow([(560, 330), (560, 470), (430, 470), (430, 500)], "Wi-Fi", at=(495, 462), dashed=True, both=True)
    d.arrow([(620, 330), (620, 440), (915, 440), (915, 490)], "Bluetooth / Wi-Fi", at=(700, 432), dashed=True,
            both=True)
    d.arrow([(530, 540), (600, 540)], both=True, dashed=True)
    d.save("final/block-diagram")


def prototype():
    d = Diagram(1100, 640, "Proof of concept (prototype boards)")
    d.frame(250, 60, 600, 450, "Motherboard (low voltage)")
    d.box(450, 180, 200, 220, "ESP32-S3-DevKitC-1", ["ESP-IDF firmware", "smart mode", "test menu",
                                                     "Wi-Fi + BLE"], "brain")
    for i, (title, note) in enumerate([("BME280", "I2C"), ("SCD41", "I2C, to buy"), ("DS3231 clock", "I2C"),
                                       ("DS18B20", "1-Wire")]):
        y = 95 + i * 80
        d.box(270, y, 140, 58, title, [note], "sense")
        d.arrow([(410, y + 29), (450, max(190, min(390, y + 29)))])
    for i, (title, note) in enumerate([("OLED", "I2C"), ("Knob + button", "EC11, to buy"),
                                       ("LEDs + buzzer", "warnings"), ("IR TX + RX", "BLDC fan remote")]):
        y = 95 + i * 80
        d.box(690, y, 140, 58, title, [note], "out")
        d.arrow([(650, max(190, min(390, y + 29))), (690, y + 29)])
    d.box(270, 420, 180, 70, "Relay module", ["4 speed steps"], "out")
    d.arrow([(480, 400), (480, 455), (450, 455)])
    d.box(900, 400, 170, 80, "BLDC fan", ["Atomberg etc.", "no mains board"], "out")
    d.arrow([(830, 364), (900, 420)], "infrared", at=(880, 376), dashed=True)
    d.box(250, 540, 600, 80, "Mains board (only for ordinary fans)",
          ["HLK-5M03, zero-cross (H11AA1), TRIAC (MOC3023 + BTA16)"], "mains")
    d.arrow([(550, 400), (550, 540)], "4-wire JST: 3V3, GND, TRIAC, zero-cross", at=(690, 530), both=True)
    d.box(30, 560, 160, 60, "Ordinary fan", [], "out")
    d.arrow([(250, 590), (190, 590)], "230 V", colour="#c0392b")
    d.box(900, 110, 170, 80, "Laptop app", ["SmartKnob Studio", "setup + updates"], "phone")
    d.arrow([(600, 180), (600, 86), (875, 86), (875, 150), (900, 150)], "Bluetooth / Wi-Fi", at=(745, 80),
            dashed=True, both=True)
    d.save("prototype/block-diagram")


def modules_text(names):
    return " · ".join(names.split())


def prototype_firmware():
    d = Diagram(1100, 650, "Prototype firmware layers (ESP-IDF)")
    layers = [("application", "menu · smart_mode · diagnostics · fan_controller · command (app protocol)", "brain"),
              ("device_abstraction", modules_text("screen user_input room_sensors fan_output"), "phone"),
              ("device_drivers", modules_text("bme280 ds3231 ds18b20 oled input indicator relay triac ir"), "sense"),
              ("infrastructure", "web_service", "out"),
              ("shared with the final product",
               modules_text("settings_store ble_service wifi_service ota_service clock_service i2c_bus scd41 knobcore"),
               "plain"),
              ("config + libraries", modules_text("board_config third_party"), "plain")]
    for i, (name, modules, kind) in enumerate(layers):
        y = 65 + i * 95
        d.box(80, y, 940, 70, name, [modules], kind)
    d.arrow([(50, 80), (50, 320)], colour="#374151")
    d.text(28, 200, "uses", 12, colour="#374151")
    d.save("prototype/firmware-layers")


def final_firmware():
    d = Diagram(1100, 610, "Final product firmware layers (ESP-IDF)")
    d.text(400, 72, "Knob: firmware/dial (M5Stack Dial)", 14, bold=True)
    d.text(905, 72, "Room pod: firmware/room_pod", 14, bold=True)
    knob = [("application", "fan_controller · command (app, web, MQTT) · ui", "brain"),
            ("device_abstraction", "screen (M5GFX) · user_input · fan_output · room_pod", "phone"),
            ("device_drivers", modules_text("relay encoder buzzer rtc"), "sense"),
            ("infrastructure", modules_text("web_service mqtt_service pod_store atomberg_client"), "out")]
    for i, (name, modules, kind) in enumerate(knob):
        d.box(80, 85 + i * 100, 640, 80, name, [modules], kind)
    d.box(740, 85, 330, 80, "application", ["pod_service"], "brain")
    d.box(740, 285, 330, 80, "device_drivers", ["remote (IR / 433 MHz) · sht40"], "sense")
    d.box(80, 495, 990, 90, "shared: firmware/components and firmware/libraries",
          [modules_text("ota_service settings_store radio_link ble_service wifi_service clock_service"),
           "i2c_bus · scd41_driver · knobcore (logic tested on the PC)"], "plain")
    d.arrow([(50, 100), (50, 440)], colour="#374151")
    d.text(28, 270, "uses", 12, colour="#374151")
    d.save("final/firmware-layers")


def stl_triangles(path, dx=0.0, dy=0.0, dz=0.0):
    with open(path, "rb") as f:
        data = f.read()
    count = struct.unpack_from("<I", data, 80)[0]
    out = []
    for i in range(count):
        v = struct.unpack_from("<12f", data, 84 + i * 50)[3:]
        out.append([(v[k] + dx, v[k + 1] + dy, v[k + 2] + dz) for k in (0, 3, 6)])
    return out


def render_mesh(triangles, width=900, height=800, azimuth=-55.0, elevation=32.0):
    """Orthographic z-buffer render with flat shading."""
    import numpy as np

    tri = np.array(triangles, dtype=float)
    a, e = np.radians(azimuth), np.radians(elevation)
    yaw = np.array([[np.cos(a), -np.sin(a), 0], [np.sin(a), np.cos(a), 0], [0, 0, 1]])
    pitch = np.array([[1, 0, 0], [0, np.sin(e), np.cos(e)], [0, -np.cos(e), np.sin(e)]])
    view = tri @ yaw.T @ pitch.T  # x right, y up, z towards the viewer
    normals = np.cross(view[:, 1] - view[:, 0], view[:, 2] - view[:, 0])
    normals /= np.linalg.norm(normals, axis=1, keepdims=True) + 1e-12
    light = np.array([-0.35, 0.55, 0.76])
    shade = 0.35 + 0.65 * np.abs(normals @ (light / np.linalg.norm(light)))

    points = view.reshape(-1, 3)
    low, high = points.min(0), points.max(0)
    scale = 0.9 * min(width / (high[0] - low[0]), height / (high[1] - low[1]))
    centre = (low + high) / 2
    image = np.ones((height, width, 3))
    depth = np.full((height, width), -np.inf)
    colour = np.array([0.56, 0.66, 0.79])
    for t, s in zip(view, shade):
        p = np.column_stack(((t[:, 0] - centre[0]) * scale + width / 2,
                             height / 2 - (t[:, 1] - centre[1]) * scale))
        x0, y0 = np.floor(p.min(0)).astype(int).clip(0)
        x1, y1 = np.ceil(p.max(0)).astype(int)
        x1, y1 = min(x1, width - 1), min(y1, height - 1)
        d = (p[1, 1] - p[2, 1]) * (p[0, 0] - p[2, 0]) + (p[2, 0] - p[1, 0]) * (p[0, 1] - p[2, 1])
        if abs(d) < 1e-9 or x1 < x0 or y1 < y0:
            continue
        xs, ys = np.meshgrid(np.arange(x0, x1 + 1), np.arange(y0, y1 + 1))
        u = ((p[1, 1] - p[2, 1]) * (xs - p[2, 0]) + (p[2, 0] - p[1, 0]) * (ys - p[2, 1])) / d
        v = ((p[2, 1] - p[0, 1]) * (xs - p[2, 0]) + (p[0, 0] - p[2, 0]) * (ys - p[2, 1])) / d
        w = 1 - u - v
        z = u * t[0, 2] + v * t[1, 2] + w * t[2, 2]
        hit = (u >= -1e-6) & (v >= -1e-6) & (w >= -1e-6) & (z > depth[ys, xs])
        depth[ys[hit], xs[hit]] = z[hit]
        image[ys[hit], xs[hit]] = colour * s
    return image


def case_renders():
    """Renders the actual STL files, lid lifted above its base."""
    import matplotlib

    matplotlib.use("Agg")
    import matplotlib.pyplot as plt

    mech = os.path.join(ROOT, "mechanical")
    figure, axes = plt.subplots(1, 2, figsize=(14, 6.5), dpi=130)
    cases = [("Fan-driver box, 75 x 61 mm", "fan-driver", 70.0), ("Room-pod case, 73 x 57 mm", "room-pod", 60.0)]
    for axis, (title, stem, lift) in zip(axes, cases):
        parts = stl_triangles(os.path.join(mech, stem + "-base.stl"))
        parts += stl_triangles(os.path.join(mech, stem + "-lid.stl"), dz=lift)
        axis.imshow(render_mesh(parts), interpolation="antialiased")
        axis.set_title(title)
        axis.set_axis_off()
    figure.tight_layout()
    figure.savefig(os.path.join(HERE, "final", "enclosures.png"))


if __name__ == "__main__":
    final_product()
    final_firmware()
    prototype()
    prototype_firmware()
    case_renders()
    print("diagrams written to", HERE)
