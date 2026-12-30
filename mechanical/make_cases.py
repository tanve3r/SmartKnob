#*******************************************************************************
#  PROJECT          SmartKnob
#  COMP_ABBREV      (MEC) Mechanical Tools
#  AUTHOR           Tanveer
#*******************************************************************************
#  Description      Mechanical Tools script
#*******************************************************************************

"""Generate the printable enclosures (binary STL).  pip install manifold3d

Coordinates follow the PCB layout in hardware/tools/design.py (mm, origin at the board's
top-left corner); Y is flipped so the parts match the board seen from the component side.
"""
import os
import struct

from manifold3d import Manifold

HERE = os.path.dirname(os.path.abspath(__file__))
WALL = 2.0
STANDOFF = 4.0  # clears the through-hole leads
PCB = 1.6


def box(x0, y0, z0, x1, y1, z1):
    return Manifold.cube([x1 - x0, y1 - y0, z1 - z0]).translate([x0, y0, z0])


def cylinder(height, diameter):
    return Manifold.cylinder(height, diameter / 2, diameter / 2, 48)


def post(x, y, outer, pilot, height):
    return (cylinder(height, outer) - cylinder(height, pilot)).translate([x, y, 0])


def hole(x, y, diameter, z0, z1):
    return cylinder(z1 - z0, diameter).translate([x, y, z0])


def write_stl(part, name):
    mesh = part.to_mesh()
    points, triangles = mesh.vert_properties, mesh.tri_verts
    path = os.path.join(HERE, name)
    with open(path, "wb") as f:
        f.write(name.encode().ljust(80, b" "))
        f.write(struct.pack("<I", len(triangles)))
        for tri in triangles:
            a, b, c = (points[int(i)][:3] for i in tri)
            u, v = b - a, c - a
            n = (u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0])
            length = sum(k * k for k in n) ** 0.5 or 1.0
            f.write(struct.pack("<12fH", *(k / length for k in n), *a, *b, *c, 0))
    bounds = part.bounding_box()
    size = [round(bounds[i + 3] - bounds[i], 1) for i in range(3)]
    print("%-26s %s mm, %d bodies, volume %.0f mm3" % (name, size, len(part.decompose()), part.volume()))


def shell(x0, y0, x1, y1, inner_height):
    """Open tray with a floor at z = -WALL."""
    return (box(x0 - WALL, y0 - WALL, -WALL, x1 + WALL, y1 + WALL, inner_height)
            - box(x0, y0, 0, x1, y1, inner_height))


def lid(x0, y0, x1, y1, inner_height, clearance=0.25):
    top = box(x0 - WALL, y0 - WALL, inner_height, x1 + WALL, y1 + WALL, inner_height + WALL)
    lip = (box(x0 + clearance, y0 + clearance, inner_height - 2.5, x1 - clearance, y1 - clearance, inner_height)
           - box(x0 + clearance + 1.2, y0 + clearance + 1.2, inner_height - 2.5,
                 x1 - clearance - 1.2, y1 - clearance - 1.2, inner_height))
    return top + lip


def fan_driver():
    width, height = 70.0, 56.0

    def fy(y):
        return height - y

    x0, y0, x1, y1 = -0.5, -0.5, width + 0.5, height + 0.5
    inner = STANDOFF + PCB + 18.0
    deck = STANDOFF + PCB
    base = shell(x0, y0, x1, y1, inner)
    for x, y in ((67, 3), (67, 53)):
        base += post(x, fy(y), 4.4, 1.7, STANDOFF)
    for x, y in ((0.75, 0.75), (0.75, 55.25), (22, 0.75), (22, 55.25)):  # rests with no screw
        base += box(x - 1.25, fy(y) - 1.25, 0, x + 1.25, fy(y) + 1.25, STANDOFF)
    # Wire entries: two mains terminal blocks (left) and the Dial cables (right).
    for top, bottom in ((3.0, 24.0), (28.0, 49.0)):
        base -= box(x0 - WALL, fy(bottom), deck + 1.0, x0, fy(top), deck + 8.0)
    base -= box(x1, fy(49.0), deck + 1.0, x1 + WALL, fy(7.0), deck + 10.0)
    write_stl(base, "fan-driver-base.stl")
    # The lid lip stops above the tallest component and has no openings over mains parts.
    cover = lid(x0, y0, x1, y1, inner)
    write_stl(cover.translate([0, 0, -inner]), "fan-driver-lid.stl")


def room_pod():
    height = 48.0

    def fy(y):
        return height - y

    # Extra room beyond the top edge for the antenna module and the upward IR LED.
    x0, y0, x1, y1 = -0.5, -0.5, 68.5, fy(-4.5)
    inner = STANDOFF + PCB + 13.0
    deck = STANDOFF + PCB
    base = shell(x0, y0, x1, y1, inner)
    for x, y in ((3, 3), (3, 45), (65, 45), (65, 3)):
        base += post(x, fy(y), 4.4, 1.7, STANDOFF)
    base -= box(32 - 5.0, y0 - WALL, deck - 0.3, 32 + 5.0, y0, deck + 3.6)  # USB-C
    ir = cylinder(WALL + 2, 5.6).rotate([-90, 0, 0])
    base -= ir.translate([50.2, y1 - 1, deck + 3.0])  # D1, pointing up at the fan
    for k in range(6):  # air flow past the CO2 and temperature sensors
        y = fy(20 + k * 4.0)
        base -= box(x0 - WALL, y - 1.0, deck, x0, y + 1.0, inner - 4.0)
    for k in range(4):
        x = 4.0 + k * 3.5
        base -= box(x, y0 - WALL, deck, x + 1.8, y0, inner - 4.0)
    write_stl(base, "room-pod-base.stl")

    cover = lid(x0, y0, x1, y1, inner)
    cut = lambda x, y, d: hole(x, fy(y), d, inner - 3, inner + WALL + 1)  # noqa: E731
    cover -= cut(58.8, 8.5, 5.4)    # D2 IR LED
    cover -= cut(54.5, 28.0, 6.0)   # IR receiver (bend it to face the lid)
    cover -= cut(46.0, 44.0, 2.0) + cut(54.0, 44.0, 2.0)   # reset / pair buttons
    cover -= cut(60.0, 39.0, 2.0) + cut(64.5, 39.0, 2.0)   # status LEDs
    for k in range(6):
        y = fy(18 + k * 4.5)
        cover -= box(3.0, y - 1.0, inner - 3, 15.0, y + 1.0, inner + WALL + 1)
    write_stl(cover.translate([0, 0, -inner]), "room-pod-lid.stl")


if __name__ == "__main__":
    fan_driver()
    room_pod()
