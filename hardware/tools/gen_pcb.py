#*******************************************************************************
#  PROJECT          SmartKnob
#  COMP_ABBREV      (HWT) Hardware Tools
#  AUTHOR           Tanveer
#*******************************************************************************
#  Description      Hardware Tools script
#*******************************************************************************

"""Build, route and save both PCBs. Run with KiCad's Python after gen_schematic.py."""
import gc
import json
import os
import sys

import pcbnew

from gen_schematic import BOARDS, HW, KICAD, uid
from check_netlist import netlist_of
from router import B, F, Router, Shape

OX, OY = 50.0, 50.0
MAINS_GAP = 6.4
MAINS_MAINS_GAP = 2.5


def mm(v):
    return pcbnew.FromMM(v)


def vec(x, y):
    return pcbnew.VECTOR2I(mm(x + OX), mm(y + OY))


def local(p):
    return pcbnew.ToMM(p.x) - OX, pcbnew.ToMM(p.y) - OY


def load_footprint(spec):
    lib, name = spec.split(":")
    fp = pcbnew.FootprintLoad(os.path.join(KICAD, "footprints", lib + ".pretty"), name)
    if fp is None:
        raise KeyError(spec)
    fp.SetFPID(pcbnew.LIB_ID(lib, name))
    return fp


def move_pads(fp, pads):
    """Reposition pads (footprint coordinates) for bent legs; extra positions add duplicate holes."""
    for number, positions in pads.items():
        pad = next(p for p in fp.Pads() if p.GetNumber() == number)
        x, y = positions[0]
        pad.SetPosition(pcbnew.VECTOR2I(mm(x), mm(y)))
        for x, y in positions[1:]:
            extra = pcbnew.PAD(fp)
            extra.SetNumber(number)
            extra.SetAttribute(pad.GetAttribute())
            extra.SetShape(pad.GetShape())
            extra.SetSize(pad.GetSize())
            extra.SetDrillSize(pad.GetDrillSize())
            extra.SetLayerSet(pad.GetLayerSet())
            extra.SetPosition(pcbnew.VECTOR2I(mm(x), mm(y)))
            fp.Add(extra)


def tidy_reference(fp):
    """Keep silkscreen readable: small SMD parts are labelled on the assembly (Fab) layer only."""
    ref = fp.Reference()
    ref.SetTextSize(pcbnew.VECTOR2I(mm(0.8), mm(0.8)))
    ref.SetTextThickness(mm(0.12))
    box = fp.GetBoundingBox(False)
    centre = box.GetCenter()
    if fp.GetAttributes() & pcbnew.FP_SMD:
        ref.SetLayer(pcbnew.F_Fab)
    ref.SetPosition(centre)
    ref.SetKeepUpright(True)
    text = ref.GetBoundingBox()
    if any(text.Intersects(pad.GetBoundingBox()) for pad in fp.Pads()):
        ref.SetLayer(pcbnew.F_Fab)


def add_line(board, a, b, layer=pcbnew.Edge_Cuts, width=0.1):
    s = pcbnew.PCB_SHAPE(board, pcbnew.SHAPE_T_SEGMENT)
    s.SetStart(vec(*a))
    s.SetEnd(vec(*b))
    s.SetLayer(layer)
    s.SetWidth(mm(width))
    board.Add(s)


def add_rect(board, x0, y0, x1, y1):
    pts = [(x0, y0), (x1, y0), (x1, y1), (x0, y1)]
    for a, b in zip(pts, pts[1:] + pts[:1]):
        add_line(board, a, b)


def add_text(board, x, y, text, size, layer=pcbnew.F_SilkS):
    t = pcbnew.PCB_TEXT(board)
    t.SetText(text)
    t.SetPosition(vec(x, y))
    t.SetLayer(layer)
    t.SetTextSize(pcbnew.VECTOR2I(mm(size), mm(size)))
    t.SetTextThickness(mm(size * 0.15))
    board.Add(t)


def pad_shapes(fp, netname_of):
    """Router geometry for every pad of a placed footprint."""
    shapes, by_net = [], {}
    for pad in fp.Pads():
        x, y = local(pad.GetPosition())
        box = pad.GetBoundingBox()
        hw, hh = pcbnew.ToMM(box.GetWidth()) / 2, pcbnew.ToMM(box.GetHeight()) / 2
        attr = pad.GetAttribute()
        if attr == pcbnew.PAD_ATTRIB_NPTH:
            d = pad.GetDrillSize()
            r = max(pcbnew.ToMM(d.x), pcbnew.ToMM(d.y)) / 2
            shapes.append(Shape(None, (F, B), "circle", x, y, r))
            continue
        if attr == pcbnew.PAD_ATTRIB_PTH:
            layers = (F, B)
        elif pad.IsOnLayer(pcbnew.F_Cu):
            layers = (F,)
        elif pad.IsOnLayer(pcbnew.B_Cu):
            layers = (B,)
        else:
            continue
        net = netname_of(fp.GetReference(), pad.GetNumber())
        if pad.GetShape() == pcbnew.PAD_SHAPE_CIRCLE:
            shape = Shape(net, layers, "circle", x, y, hw)
        else:
            shape = Shape(net, layers, "rect", x, y, hw, hh)
        shapes.append(shape)
        if net and not net.startswith("unconnected-"):
            by_net.setdefault(net, []).append(shape)
    return shapes, by_net


def write_project(board_def, folder, nc_nets=(), close=()):
    name = board_def["name"]
    fan = bool(board_def["mains_nets"])

    def netclass(cname, clearance, track, via, drill, priority):
        return {"name": cname, "clearance": clearance, "track_width": track, "via_diameter": via,
                "via_drill": drill, "priority": priority, "bus_width": 12, "wire_width": 6,
                "diff_pair_gap": 0.25, "diff_pair_via_gap": 0.25, "diff_pair_width": 0.2,
                "line_style": 0, "microvia_diameter": 0.3, "microvia_drill": 0.1,
                "pcb_color": "rgba(0, 0, 0, 0.000)", "schematic_color": "rgba(0, 0, 0, 0.000)",
                "tuning_profile": ""}

    via, drill = board_def.get("via", (1.0, 0.5) if fan else (0.6, 0.3))
    classes = [netclass("Default", board_def["clearance"], board_def["track"]["default"], via, drill, 2147483647)]
    if fan:
        classes.append(netclass("Mains", board_def["clearance"], board_def["track"]["mains"], via, drill, 0))
    pro = {
        "board": {"design_settings": {
            # Every pad on a poured net also has a routed track, so a partial thermal relief is harmless.
            "rule_severities": {"starved_thermal": "warning"},
            "rules": {
                "min_clearance": 0.15, "min_track_width": 0.15, "min_via_diameter": 0.6,
                "min_through_hole_diameter": 0.2, "min_via_annular_width": 0.13,
                "min_copper_edge_clearance": 0.3, "min_hole_clearance": 0.2, "min_hole_to_hole": 0.25}}},
        "meta": {"filename": name + ".kicad_pro", "version": 3},
        "net_settings": {"classes": classes, "meta": {"version": 4},
                         "netclass_patterns": [{"netclass": "Mains", "pattern": n}
                                               for n in board_def["mains_nets"]]
                         # Parentheses are escaped with wildcards in KiCad's pattern syntax.
                         + [{"netclass": "Mains", "pattern": n.replace("(", "?").replace(")", "?")}
                            for n in nc_nets]},
    }
    with open(os.path.join(folder, name + ".kicad_pro"), "w", encoding="utf-8", newline="\n") as f:
        json.dump(pro, f, indent=2)
    if fan:
        gap = board_def.get("mains_gap", MAINS_GAP)
        between = "A.hasNetclass('Mains') && B.hasNetclass('Mains') && A.NetName != B.NetName"
        for pair in close:
            a, b = sorted(pair)
            between += " && !(A.NetName == '%s' && B.NetName == '%s')" % (a, b)
            between += " && !(A.NetName == '%s' && B.NetName == '%s')" % (b, a)
        rules = [
            "(version 1)",
            "# Reinforced insulation between 230 VAC and the low-voltage side",
            '(rule "mains to low voltage"',
            "  (condition \"A.hasNetclass('Mains') && !B.hasNetclass('Mains')\")",
            "  (constraint clearance (min %.1fmm))" % gap,
            "  (constraint creepage (min %.1fmm)))" % gap,
            '(rule "between mains nets"',
            "  (condition \"%s\")" % between,
            "  (constraint clearance (min %.1fmm)))" % MAINS_MAINS_GAP,
        ]
        with open(os.path.join(folder, name + ".kicad_dru"), "w", encoding="utf-8", newline="\n") as f:
            f.write("\n".join(rules) + "\n")


def build(board_def):
    name = board_def["name"]
    folder = os.path.join(HW, name)
    path = os.path.join(folder, name + ".kicad_pcb")
    width, height = board_def["size"]
    print("==", name)

    pin_nets = {}
    for net, nodes in netlist_of(board_def).items():
        for ref, pin in nodes:
            pin_nets[(ref, pin)] = net
    unconnected = netlist_unconnected(board_def)
    pin_nets.update(unconnected)

    board = pcbnew.BOARD()
    nets = {}
    for net in sorted(set(pin_nets.values())):
        item = pcbnew.NETINFO_ITEM(board, net)
        board.Add(item)
        nets[net] = item

    add_rect(board, 0, 0, width, height)
    for slot in board_def["slots"]:
        add_rect(board, *slot)

    mains = set(board_def["mains_nets"])
    close = {frozenset(pair) for pair in board_def.get("mains_close", [])}
    gap = board_def.get("mains_gap", MAINS_GAP)

    # Unused pads that belong to the mains side (e.g. an NC pin between two live pins).
    nc_nets = []
    for ref, pin in board_def.get("nc_mains", []):
        name_of_nc = unconnected[(ref, pin)]
        neighbours = next(p for p in board_def["parts"] if p.ref == ref).pins.values()
        nc_nets.append(name_of_nc)
        close |= {frozenset((name_of_nc, n)) for n in neighbours if n in mains}
    mains |= set(nc_nets)

    def clearance(a, b):
        if (a in mains) != (b in mains):
            return gap + 0.1
        if a in mains and frozenset((a, b)) not in close:
            return MAINS_MAINS_GAP + 0.1
        if a is None or b is None:
            return max(board_def["clearance"], 0.25)
        return board_def["clearance"]

    router = Router(width, height, board_def["grid"], clearance, slots=board_def["slots"])
    pads_by_net = {}

    def place(fp, x, y, rot):
        board.Add(fp)
        fp.SetPosition(vec(x, y))
        fp.SetOrientationDegrees(rot)

    for part in board_def["parts"]:
        fp = load_footprint(part.footprint)
        move_pads(fp, part.pads)
        fp.SetReference(part.ref)
        fp.SetValue(part.value)
        place(fp, *part.at)
        fp.SetPath(pcbnew.KIID_PATH("/" + uid(name, part.ref)))
        fp.SetDNP(not part.fit)
        for field, value in (("MPN", part.mpn), ("Note", part.note)):
            fp.SetField(field, value)
            fp.GetField(field).SetVisible(False)
        tidy_reference(fp)
        for pad in fp.Pads():
            net = pin_nets.get((part.ref, pad.GetNumber()))
            if net:
                pad.SetNet(nets[net])
        shapes, by_net = pad_shapes(fp, lambda ref, num: pin_nets.get((ref, num)))
        router.shapes += shapes
        for net, pads in by_net.items():
            pads_by_net.setdefault(net, []).extend(pads)
        for zone in fp.Zones():
            box = zone.GetBoundingBox()
            x0, y0 = local(box.GetOrigin())
            x1, y1 = local(box.GetEnd())
            layers = tuple(lay for lay, cu in ((F, pcbnew.F_Cu), (B, pcbnew.B_Cu)) if zone.IsOnLayer(cu))
            router.keepouts.append(Shape(None, layers, "rect", (x0 + x1) / 2, (y0 + y1) / 2,
                                         (x1 - x0) / 2, (y1 - y0) / 2))

    for i, (x, y) in enumerate(board_def["holes"], 1):
        size, keepout = board_def.get("hole", ("MountingHole_2.2mm_M2", 2.0))
        fp = load_footprint("MountingHole:" + size)
        fp.SetReference("H%d" % i)
        fp.SetValue(size.split("_")[-1])
        fp.SetBoardOnly(True)
        fp.SetExcludedFromBOM(True)
        fp.SetExcludedFromPosFiles(True)
        fp.Reference().SetVisible(False)
        place(fp, x, y, 0)
        router.shapes.append(Shape(None, (F, B), "circle", x, y, keepout))

    for x, y, text, size in board_def["silk"]:
        add_text(board, x, y, text, size)
    for x0, y0, x1, y1 in board_def.get("outlines", []):
        corners = [(x0, y0), (x1, y0), (x1, y1), (x0, y1)]
        for a, b in zip(corners, corners[1:] + corners[:1]):
            add_line(board, a, b, pcbnew.F_SilkS, 0.12)

    widths = {}
    for net in pads_by_net:
        default = board_def["track"]["mains" if net in mains else "default"]
        widths[net] = board_def["power_nets"].get(net, default)
    via_dia, via_drill = board_def.get("via", (1.0, 0.5) if mains else (0.6, 0.3))
    result = router.route_all(pads_by_net, widths, via_dia, via_cost=1.5 / board_def["grid"],
                              narrow=board_def.get("narrow", 0.2 if not mains else 0.8))
    print("  adding copper")

    for net, (segments, vias) in result.items():
        for layer, p0, p1 in segments:
            t = pcbnew.PCB_TRACK(board)
            t.SetStart(vec(*p0))
            t.SetEnd(vec(*p1))
            t.SetWidth(mm(widths[net]))
            t.SetLayer(pcbnew.F_Cu if layer == F else pcbnew.B_Cu)
            t.SetNet(nets[net])
            board.Add(t)
        for x, y in vias:
            v = pcbnew.PCB_VIA(board)
            v.SetPosition(vec(x, y))
            v.SetDrill(mm(via_drill))
            v.SetWidth(mm(via_dia))
            v.SetNet(nets[net])
            board.Add(v)

    for net in board_def["zones"]:
        for layer in (pcbnew.F_Cu, pcbnew.B_Cu):
            zone = pcbnew.ZONE(board)
            zone.SetLayer(layer)
            zone.SetNet(nets[net])
            outline = zone.Outline()
            outline.NewOutline()
            for x, y in ((0.3, 0.3), (width - 0.3, 0.3), (width - 0.3, height - 0.3), (0.3, height - 0.3)):
                outline.Append(mm(x + OX), mm(y + OY))
            zone.SetLocalClearance(mm(0.2))
            zone.SetMinThickness(mm(0.2))
            zone.SetThermalReliefGap(mm(0.25))
            zone.SetThermalReliefSpokeWidth(mm(0.3))
            zone.SetIslandRemovalMode(pcbnew.ISLAND_REMOVAL_MODE_ALWAYS)
            board.Add(zone)
    print("  saving")
    pcbnew.SaveBoard(path, board)
    write_project(board_def, folder, nc_nets, close)
    if board_def["zones"]:
        # The zone filler only works reliably on a board loaded from disk with its project.
        print("  filling zones")
        board = pcbnew.LoadBoard(path)
        pcbnew.ZONE_FILLER(board).Fill(board.Zones())
        pcbnew.SaveBoard(path, board)
        write_project(board_def, folder, nc_nets, close)
    print("saved", path, "tracks:", sum(len(r[0]) for r in result.values()),
          "vias:", sum(len(r[1]) for r in result.values()))


def netlist_unconnected(board_def):
    """KiCad names for deliberately unconnected pins, so the PCB matches the schematic."""
    import subprocess
    import tempfile
    from check_netlist import CLI
    from gen_schematic import children, parse
    out = os.path.join(tempfile.gettempdir(), board_def["name"] + ".net")
    with open(out, encoding="utf-8") as f:
        tree = parse(f.read())
    pins = {}
    for net in children(children(tree, "nets")[0], "net"):
        netname = str(children(net, "name")[0][1])
        if netname.startswith("unconnected-"):
            for node in children(net, "node"):
                pins[(str(children(node, "ref")[0][1]), str(children(node, "pin")[0][1]))] = netname
    return pins


if __name__ == "__main__":
    # KiCad's SWIG wrappers can crash Python when the garbage collector runs mid-build.
    gc.disable()
    wanted = sys.argv[1:]
    for b in BOARDS:
        if not wanted or b["name"] in wanted:
            build(b)
