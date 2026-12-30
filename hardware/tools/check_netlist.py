#*******************************************************************************
#  PROJECT          SmartKnob
#  COMP_ABBREV      (HWT) Hardware Tools
#  AUTHOR           Tanveer
#*******************************************************************************
#  Description      Hardware Tools script
#*******************************************************************************

"""Check that the KiCad netlists match design.py exactly (run after gen_schematic.py)."""
import os
import subprocess
import sys
import tempfile

from gen_schematic import BOARDS, HW, children, parse

CLI = os.environ.get("KICAD_CLI") or os.path.expandvars(
    r"%LOCALAPPDATA%\Programs\KiCad\10.0\bin\kicad-cli.exe")


def netlist_of(board):
    out = os.path.join(tempfile.gettempdir(), board["name"] + ".net")
    sch = os.path.join(HW, board["name"], board["name"] + ".kicad_sch")
    subprocess.run([CLI, "sch", "export", "netlist", "-o", out, sch], check=True, capture_output=True)
    with open(out, encoding="utf-8") as f:
        tree = parse(f.read())
    nets = {}
    for net in children(children(tree, "nets")[0], "net"):
        name = str(children(net, "name")[0][1])
        if name.startswith("unconnected-"):
            continue
        nets[name.lstrip("/")] = {(str(children(n, "ref")[0][1]), str(children(n, "pin")[0][1]))
                                  for n in children(net, "node")}
    return nets


def expected_of(board):
    nets = {}
    for part in board["parts"]:
        for pin, net in part.pins.items():
            nets.setdefault(net, set()).add((part.ref, pin))
    return nets


def main():
    failed = False
    for board in BOARDS:
        got, want = netlist_of(board), expected_of(board)
        problems = []
        for name in sorted(set(got) | set(want)):
            if got.get(name) != want.get(name):
                problems.append("%s: schematic=%s design=%s" % (name, got.get(name), want.get(name)))
        problems += ["%s: only one pin %s" % (n, p) for n, p in sorted(want.items()) if len(p) < 2]
        print(board["name"], len(want), "nets:", "OK" if not problems else "MISMATCH")
        for p in problems:
            print("  ", p)
        failed |= bool(problems)
    sys.exit(1 if failed else 0)


if __name__ == "__main__":
    main()
