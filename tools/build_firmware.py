#*******************************************************************************
#  PROJECT          SmartKnob
#  COMP_ABBREV      (BLD) Build Tools
#  AUTHOR           Tanveer
#*******************************************************************************
#  Description      Build Tools script
#*******************************************************************************

"""Test the shared logic and build the final firmware (knob and room pod).

    python tools/build_firmware.py --test     logic tests only (needs g++)
    python tools/build_firmware.py            tests, then build firmware/dial and firmware/room_pod

Run the firmware builds from an ESP-IDF 6.0 terminal (or after its export script).
The prototype firmware is a separate ESP-IDF project: see prototype/firmware.
The earlier Arduino version has its own script in backup/arduino.
"""
import os
import subprocess
import sys
import tempfile

FW = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "firmware")


def test():
    exe = os.path.join(tempfile.gettempdir(), "knobcore_test.exe")
    subprocess.run(["g++", "-std=gnu++17", "-Wall", "-Wextra", "-Werror",
                    "-I", os.path.join(FW, "libraries", "knobcore", "src"),
                    os.path.join(FW, "libraries", "knobcore", "src", "knobcore.cpp"),
                    os.path.join(FW, "test", "test_core.cpp"), "-static", "-o", exe], check=True)
    subprocess.run([exe], check=True)


def build_idf():
    idf, env = os.environ.get("IDF_PATH"), os.environ.get("IDF_PYTHON_ENV_PATH")
    if not idf or not env:
        sys.exit("ESP-IDF is not set up in this terminal; open an ESP-IDF 6.0 terminal first.")
    python = os.path.join(env, "Scripts", "python.exe") if os.name == "nt" else os.path.join(env, "bin", "python")
    for name in ("dial", "room_pod"):
        print("== building", name, flush=True)
        subprocess.run([python, os.path.join(idf, "tools", "idf.py"), "-C", os.path.join(FW, name), "build"],
                       check=True)


if __name__ == "__main__":
    test()
    if "--test" not in sys.argv:
        build_idf()
