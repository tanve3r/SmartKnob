#*******************************************************************************
#  PROJECT          SmartKnob
#  COMP_ABBREV      (HWT) Hardware Tools
#  AUTHOR           Tanveer
#*******************************************************************************
#  Description      Hardware Tools script
#*******************************************************************************

"""Generate KiCad schematics from a board design file (run with any Python 3).

The design is hardware/tools/design.py unless BOARD_DESIGN names another file.
"""
import importlib.util
import os
import re
import uuid

TOOLS = os.path.dirname(os.path.abspath(__file__))


def _load_design():
    path = os.environ.get("BOARD_DESIGN") or os.path.join(TOOLS, "design.py")
    spec = importlib.util.spec_from_file_location("board_design", path)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


DESIGN = _load_design()
BOARDS = DESIGN.BOARDS
# Folder that holds one sub-folder per board.
HW = getattr(DESIGN, "OUTPUT_DIR", os.path.dirname(TOOLS))
KICAD = os.environ.get("KICAD_SHARE") or os.path.expandvars(
    r"%LOCALAPPDATA%\Programs\KiCad\10.0\share\kicad")
NS = uuid.UUID("4f6c1a52-8d2e-4b7a-9c3e-1f0a5b7d9e21")


def uid(*parts):
    return str(uuid.uuid5(NS, "/".join(parts)))


class Q(str):
    """A quoted s-expression string."""


def parse(text):
    stack = [[]]
    for tok in re.findall(r'"(?:\\.|[^"\\])*"|\(|\)|[^\s()"]+', text):
        if tok == "(":
            stack.append([])
        elif tok == ")":
            node = stack.pop()
            stack[-1].append(node)
        elif tok[0] == '"':
            stack[-1].append(Q(tok[1:-1]))
        else:
            stack[-1].append(tok)
    return stack[0][0]


def dump(node, depth=0):
    if isinstance(node, Q):
        return '"%s"' % node
    if not isinstance(node, list):
        return str(node)
    if not any(isinstance(c, list) for c in node):
        return "(" + " ".join(dump(c) for c in node) + ")"
    pad = "\t" * (depth + 1)
    head = [dump(c) for c in node if not isinstance(c, list)]
    body = [pad + dump(c, depth + 1) for c in node if isinstance(c, list)]
    return "(" + " ".join(head) + "\n" + "\n".join(body) + "\n" + "\t" * depth + ")"


def children(node, key):
    return [c for c in node if isinstance(c, list) and c and c[0] == key]


_cache = {}


def _read_symbol(lib, name):
    base = os.path.join(KICAD, "symbols", lib)
    path = os.path.join(base + ".kicad_symdir", name + ".kicad_sym")
    if not os.path.exists(path):
        path = base + ".kicad_sym"
    if path not in _cache:
        with open(path, encoding="utf-8") as f:
            _cache[path] = parse(f.read())
    for sym in children(_cache[path], "symbol"):
        if sym[1] == name:
            return sym
    raise KeyError(lib + ":" + name)


def load_symbol(lib_id):
    """Return the library symbol, flattened if it derives from another one."""
    lib, name = lib_id.split(":")
    sym = _read_symbol(lib, name)
    ext = children(sym, "extends")
    if ext:
        parent_name = str(ext[0][1])
        parent = _read_symbol(lib, parent_name)
        props = {p[1]: p for p in children(parent, "property")}
        props.update({p[1]: p for p in children(sym, "property")})
        out = ["symbol", Q(name)]
        for c in parent[2:]:
            if isinstance(c, list) and c[0] == "property":
                continue
            if isinstance(c, list) and c[0] == "symbol":
                c = ["symbol", Q(name + c[1][len(parent_name):])] + c[2:]
            out.append(c)
        sym = out[:2] + list(props.values()) + out[2:]
    return ["symbol", Q(lib_id)] + sym[2:]


def symbol_pins(sym):
    pins = []
    for unit in children(sym, "symbol"):
        for pin in children(unit, "pin"):
            at = children(pin, "at")[0]
            number = str(children(pin, "number")[0][1])
            pins.append((number, float(at[1]), float(at[2]), int(float(at[3]))))
    return pins


def snap(v):
    return round(round(v / 1.27) * 1.27, 4)


def font(justify=None, size=1.27):
    e = ["effects", ["font", ["size", size, size]]]
    if justify:
        e.append(["justify", justify])
    return e


def prop(name, value, x, y, hide=False):
    p = ["property", Q(name), Q(value), ["at", x, y, 0]]
    if hide:
        p.append(["hide", "yes"])
    p.append(font())
    return p


class Sheet:
    def __init__(self, board):
        self.board = board
        self.name = board["name"]
        self.root = uid(self.name, "sheet")
        self.libs = {}
        self.items = []

    def add_symbol(self, ref, lib_id, value, x, y, footprint="", mpn="", note="", dnp=False):
        sym = self.libs.setdefault(lib_id, load_symbol(lib_id))
        pins = symbol_pins(sym)
        ys = [y - p[2] for p in pins]
        flag = ref.startswith("#")
        if len(pins) == 2 and all(p[3] in (90, 270) for p in pins):
            ref_prop = prop("Reference", ref, x + 2.54, y - 1.27)
            value_prop = prop("Value", value, x + 2.54, y + 1.27)
            ref_prop[-1], value_prop[-1] = font("left"), font("left")
        else:
            ref_prop = prop("Reference", ref, x, snap(min(ys) - 6.35), flag)
            value_prop = prop("Value", value, x, snap(max(ys) + 6.35))
        node = ["symbol", ["lib_id", Q(lib_id)], ["at", x, y, 0], ["unit", 1],
                ["exclude_from_sim", "no"], ["in_bom", "no" if flag else "yes"], ["on_board", "yes"],
                ["dnp", "yes" if dnp else "no"], ["uuid", Q(uid(self.name, ref))],
                ref_prop,
                value_prop,
                prop("Footprint", footprint, x, y, True),
                prop("Datasheet", "", x, y, True),
                prop("MPN", mpn, x, y, True),
                prop("Note", note, x, y, True)]
        for number in dict.fromkeys(p[0] for p in pins):
            node.append(["pin", Q(number), ["uuid", Q(uid(self.name, ref, "pin", number))]])
        node.append(["instances", ["project", Q(self.name),
                                   ["path", Q("/" + self.root), ["reference", Q(ref)], ["unit", 1]]]])
        self.items.append(node)
        return pins

    def connect(self, ref, pins, nets, x, y):
        done = {}
        for number, px, py, angle in pins:
            at = (snap(x + px), snap(y - py))
            net = nets.get(number)
            if at in done:
                if done[at] != net:
                    raise ValueError("%s: stacked pin %s on different nets" % (ref, number))
                continue
            done[at] = net
            if net is None:
                self.items.append(["no_connect", ["at", at[0], at[1]],
                                   ["uuid", Q(uid(self.name, ref, "nc", number))]])
                continue
            rot, just = {0: (180, "right"), 180: (0, "left"), 90: (270, "right"), 270: (90, "left")}[angle]
            self.items.append(["global_label", Q(net), ["shape", "passive"], ["at", at[0], at[1], rot],
                               ["fields_autoplaced", "yes"], font(just),
                               ["uuid", Q(uid(self.name, ref, "label", number))]])

    def text(self, s, x, y, size=2.54):
        self.items.append(["text", Q(s), ["exclude_from_sim", "no"], ["at", x, y, 0],
                           font("left", size), ["uuid", Q(uid(self.name, "text", s))]])

    def write(self, path):
        doc = ["kicad_sch", ["version", 20250114], ["generator", Q("smartknob")],
               ["generator_version", Q("1.0")], ["uuid", Q(self.root)],
               ["paper", Q(self.board.get("paper", "A3"))],
               ["title_block", ["title", Q(self.board["title"])], ["rev", Q("A")],
                ["company", Q("SmartKnob")],
                ["comment", 1, Q("Generated by hardware/tools/gen_schematic.py")]],
               ["lib_symbols"] + list(self.libs.values())] + self.items + [
               ["sheet_instances", ["path", Q("/"), ["page", Q("1")]]], ["embedded_fonts", "no"]]
        with open(path, "w", encoding="utf-8", newline="\n") as f:
            f.write(dump(doc) + "\n")


def build(board):
    sheet = Sheet(board)
    sections = {}
    for part in board["parts"]:
        sections.setdefault(part.section, []).append(part)

    paper_right = {"A3": 405.0, "A2": 579.0}[board.get("paper", "A3")]
    left, right, x, y, row_h = 15.0, paper_right, 15.0, 20.0, 0.0
    for title, parts in sections.items():
        cells = []
        for part in parts:
            sym = sheet.libs.setdefault(part.symbol, load_symbol(part.symbol))
            pins = symbol_pins(sym)
            xs = [p[1] for p in pins] + [-5.08, 5.08]
            ys = [p[2] for p in pins] + [-3.81, 3.81]
            label = max([len(n) for n in part.pins.values()] + [4]) * 1.1 + 4
            cells.append((part, min(xs), max(xs), min(ys), max(ys), label))
        width = sum(c[2] - c[1] + 2 * c[5] + 4 for c in cells)
        if x > left and x + min(width, 120) > right:
            x, y, row_h = left, y + row_h + 8, 0.0
        sheet.text(title, snap(x), snap(y))
        cx, cy, line_h, sec_w, sec_h = x, y + 4, 0.0, 0.0, 4.0
        for part, x0, x1, y0, y1, label in cells:
            w, h = x1 - x0 + 2 * label + 4, y1 - y0 + 20
            if cx > x and cx + w > right:
                cx, cy, line_h = x, cy + line_h, 0.0
            px, py = snap(cx + label - x0), snap(cy + 10 + y1)
            pins = sheet.add_symbol(part.ref, part.symbol, part.value, px, py, part.footprint,
                                    part.mpn, part.note, not part.fit)
            sheet.connect(part.ref, pins, part.pins, px, py)
            cx += w
            line_h = max(line_h, h)
            sec_w = max(sec_w, cx - x)
            sec_h = max(sec_h, cy - y + line_h)
        x += sec_w + 8
        row_h = max(row_h, sec_h)

    fy = snap(y + row_h + 20)
    for i, net in enumerate(board["pwr_flags"]):
        fx = snap(30 + 30 * i)
        ref = "#FLG%02d" % (i + 1)
        pins = sheet.add_symbol(ref, "power:PWR_FLAG", "PWR_FLAG", fx, fy)
        sheet.connect(ref, pins, {"1": net}, fx, fy)

    path = os.path.join(HW, board["name"], board["name"] + ".kicad_sch")
    os.makedirs(os.path.dirname(path), exist_ok=True)
    sheet.write(path)
    print("wrote", path, "lowest y =", fy)


if __name__ == "__main__":
    for b in BOARDS:
        build(b)
