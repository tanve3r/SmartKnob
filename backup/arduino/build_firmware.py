#*******************************************************************************
#  PROJECT          SmartKnob
#  COMP_ABBREV      (ABK) Arduino Backup
#  AUTHOR           Tanveer
#*******************************************************************************
#  Description      Arduino Backup script
#*******************************************************************************

"""Arduino backup: test its shared logic and compile the knob and pod sketches.

    python backup/arduino/build_firmware.py --test     logic tests only (needs g++)
    python backup/arduino/build_firmware.py            tests, then compile knob and pod

Compiling uses arduino-cli if it is on PATH, else the Arduino 1.8 IDE (ARDUINO_IDE).
Libraries are read from the sketchbook (SKETCHBOOK, default ~/Documents/Arduino);
the shared `knobcore` library is copied into it automatically.
"""
import os
import shutil
import subprocess
import sys
import tempfile

FW = os.path.dirname(os.path.abspath(__file__))
SKETCHES = {
    "knob": (os.path.join(FW, "knob"), "esp32:esp32:m5stack_dial:PartitionScheme=default_8MB"),
    "pod": (os.path.join(FW, "pod"), "esp32:esp32:esp32c3:CDCOnBoot=cdc,PartitionScheme=min_spiffs"),
}


def test():
    exe = os.path.join(tempfile.gettempdir(), "knobcore_test.exe")
    subprocess.run(["g++", "-std=gnu++17", "-Wall", "-Wextra", "-Werror",
                    "-I", os.path.join(FW, "libraries", "knobcore", "src"),
                    os.path.join(FW, "libraries", "knobcore", "src", "knobcore.cpp"),
                    os.path.join(FW, "test", "test_core.cpp"), "-static", "-o", exe], check=True)
    subprocess.run([exe], check=True)


def compile_sketches():
    sketchbook = os.environ.get("SKETCHBOOK") or os.path.expanduser(r"~\Documents\Arduino")
    shutil.copytree(os.path.join(FW, "libraries", "knobcore"),
                    os.path.join(sketchbook, "libraries", "knobcore"), dirs_exist_ok=True)
    cli = shutil.which("arduino-cli")
    ide = os.environ.get("ARDUINO_IDE", r"C:\Program Files (x86)\Arduino\arduino_debug.exe")
    failed = []
    for name, (folder, fqbn) in SKETCHES.items():
        sketch = os.path.join(folder, name + ".ino")
        build = os.path.join(tempfile.gettempdir(), "smartknob-build-" + name)
        if cli:
            command = [cli, "compile", "-b", fqbn, "--libraries", os.path.join(sketchbook, "libraries"),
                       "--build-path", build, sketch]
        else:
            command = [ide, "--verify", "--board", fqbn, "--pref", "sketchbook.path=" + sketchbook,
                       "--pref", "build.path=" + build, "--preserve-temp-files", sketch]
        print("== compiling", name, flush=True)
        result = subprocess.run(command, capture_output=True, text=True, errors="replace")
        output = result.stdout + result.stderr
        lines = [line for line in output.splitlines()
                 if "error" in line.lower() or line.startswith(("Sketch uses", "Global variables"))
                 or ("warning:" in line and folder in line)]
        print("\n".join(lines[:40]))
        if result.returncode:
            failed.append(name)
            print("\n".join(output.splitlines()[-25:]))
    if failed:
        sys.exit("FAILED: " + ", ".join(failed))


if __name__ == "__main__":
    test()
    if "--test" not in sys.argv:
        compile_sketches()
