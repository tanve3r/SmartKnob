#*******************************************************************************
#  PROJECT          SmartKnob
#  COMP_ABBREV      (HWT) Hardware Tools
#  AUTHOR           Tanveer
#*******************************************************************************
#  Description      Hardware Tools script
#*******************************************************************************

"""Rebuild everything: schematics, netlist check, PCBs, DRC and fabrication outputs.

    python hardware/tools/build.py            full rebuild (re-routes the PCBs)
    python hardware/tools/build.py --export   only DRC and export the existing PCBs
                                              (use after editing a board by hand in KiCad)
    python hardware/tools/build.py --design prototype/design.py     build the prototype boards
"""
import csv
import os
import shutil
import subprocess
import sys
import zipfile

sys.dont_write_bytecode = True

if "--design" in sys.argv:
    os.environ["BOARD_DESIGN"] = os.path.abspath(sys.argv[sys.argv.index("--design") + 1])

from check_netlist import CLI  # noqa: E402
from gen_schematic import BOARDS, HW  # noqa: E402

TOOLS = os.path.dirname(os.path.abspath(__file__))
KICAD_PYTHON = os.environ.get("KICAD_PYTHON") or os.path.join(os.path.dirname(CLI), "python.exe")
LAYERS = "F.Cu,B.Cu,F.Paste,F.Mask,B.Mask,F.SilkS,B.SilkS,Edge.Cuts"


def run(*args, quiet=True):
    env = dict(os.environ, PYTHONDONTWRITEBYTECODE="1")
    result = subprocess.run(args, env=env, capture_output=quiet, text=True)
    if result.returncode:
        sys.exit("FAILED: %s\n%s%s" % (" ".join(args), result.stdout or "", result.stderr or ""))


def write_bom(board, folder):
    groups = {}
    for part in board["parts"]:
        key = (part.value, part.footprint, part.mpn, part.fit, part.note)
        groups.setdefault(key, []).append(part.ref)
    with open(os.path.join(folder, board["name"] + "-bom.csv"), "w", newline="", encoding="utf-8") as f:
        out = csv.writer(f)
        out.writerow(["Qty", "References", "Value", "Manufacturer part / description", "Footprint", "Fit", "Note"])
        for (value, footprint, mpn, fit, note), refs in groups.items():
            out.writerow([len(refs), " ".join(refs), value, mpn, footprint.split(":")[1],
                          "yes" if fit else "optional", note])


def export(board):
    name = board["name"]
    folder = os.path.join(HW, name)
    pcb = os.path.join(folder, name + ".kicad_pcb")
    sch = os.path.join(folder, name + ".kicad_sch")
    fab = os.path.join(folder, "fab")
    gerbers = os.path.join(fab, "gerbers")

    run(CLI, "sch", "erc", "--severity-error", "--exit-code-violations",
        "-o", os.path.join(folder, name + "-erc.rpt"), sch)
    run(CLI, "pcb", "drc", "--schematic-parity", "--severity-error", "--exit-code-violations",
        "-o", os.path.join(folder, name + "-drc.rpt"), pcb)
    print(name, "ERC and DRC passed")

    shutil.rmtree(fab, ignore_errors=True)
    os.makedirs(gerbers)
    run(CLI, "pcb", "export", "gerbers", "-l", LAYERS, "--subtract-soldermask", "-o", gerbers + os.sep, pcb)
    run(CLI, "pcb", "export", "drill", "--format", "excellon", "--excellon-separate-th",
        "--excellon-units", "mm", "--generate-map", "--map-format", "gerberx2", "-o", gerbers + os.sep, pcb)
    with zipfile.ZipFile(os.path.join(fab, name + "-gerbers.zip"), "w", zipfile.ZIP_DEFLATED) as z:
        for item in sorted(os.listdir(gerbers)):
            z.write(os.path.join(gerbers, item), item)
    run(CLI, "pcb", "export", "pos", "--format", "csv", "--units", "mm", "--side", "front",
        "-o", os.path.join(fab, name + "-positions.csv"), pcb)
    write_bom(board, fab)
    run(CLI, "sch", "export", "pdf", "-o", os.path.join(folder, name + "-schematic.pdf"), sch)
    run(CLI, "pcb", "export", "pdf", "--mode-single", "-l", "F.Fab,Edge.Cuts",
        "-o", os.path.join(folder, name + "-assembly.pdf"), pcb)
    if board.get("fit_sheet"):
        # Printed at 100 % this shows real pad spacing: lay the modules on it before ordering.
        run(CLI, "pcb", "export", "pdf", "--mode-single", "-l", "F.SilkS,F.Mask,Edge.Cuts",
            "-o", os.path.join(folder, name + "-fit-check-1to1.pdf"), pcb)
    run(CLI, "pcb", "render", "--side", "top", "--width", "1400", "--height", "1100",
        "-o", os.path.join(folder, name + "-top.png"), pcb)
    print(name, "fabrication files in", fab)


def main():
    if "--export" not in sys.argv:
        run(sys.executable, os.path.join(TOOLS, "gen_schematic.py"), quiet=False)
        run(sys.executable, os.path.join(TOOLS, "check_netlist.py"), quiet=False)
        for board in BOARDS:
            run(KICAD_PYTHON, "-u", os.path.join(TOOLS, "gen_pcb.py"), board["name"], quiet=False)
    else:
        run(sys.executable, os.path.join(TOOLS, "check_netlist.py"), quiet=False)
    for board in BOARDS:
        export(board)


if __name__ == "__main__":
    main()
