#*******************************************************************************
#  PROJECT          SmartKnob
#  COMP_ABBREV      (APP) SmartKnob Studio
#  AUTHOR           Tanveer
#*******************************************************************************
#  Description      SmartKnob Studio script
#*******************************************************************************

"""Serves SmartKnob Studio to this computer only and opens it in its own window.

Web Bluetooth needs a secure page; http://localhost counts as one.
"""
import argparse
import http.server
import os
import subprocess
import webbrowser
from functools import partial

ROOT = os.path.dirname(os.path.abspath(__file__))


class Handler(http.server.SimpleHTTPRequestHandler):
    # Windows registry entries can map .js to text/plain, which browsers refuse for modules.
    extensions_map = {
        **http.server.SimpleHTTPRequestHandler.extensions_map,
        ".js": "text/javascript",
        ".css": "text/css",
        ".svg": "image/svg+xml",
        ".webmanifest": "application/manifest+json",
    }

    def end_headers(self):
        self.send_header("Cache-Control", "no-store")
        super().end_headers()

    def log_message(self, *args):
        pass


class Server(http.server.ThreadingHTTPServer):
    allow_reuse_address = False  # on Windows reuse would let two servers share the port


def open_window(url):
    for base in (os.environ.get("ProgramFiles(x86)"), os.environ.get("ProgramFiles"), os.environ.get("LOCALAPPDATA")):
        for relative in (r"Microsoft\Edge\Application\msedge.exe", r"Google\Chrome\Application\chrome.exe"):
            path = os.path.join(base or "", relative)
            if base and os.path.exists(path):
                subprocess.Popen([path, f"--app={url}"])
                return
    webbrowser.open(url)


def main():
    parser = argparse.ArgumentParser(description="Run SmartKnob Studio")
    parser.add_argument("--port", type=int, default=8765)
    parser.add_argument("--no-browser", action="store_true")
    args = parser.parse_args()
    url = f"http://localhost:{args.port}/"
    try:
        server = Server(("127.0.0.1", args.port), partial(Handler, directory=ROOT))
    except OSError:
        print(f"Port {args.port} is busy; SmartKnob Studio is probably already running.")
        if not args.no_browser:
            open_window(url)
        return
    print(f"SmartKnob Studio: {url}\nKeep this window open while you use the app. Ctrl+C to stop.")
    if not args.no_browser:
        open_window(url)
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        pass


if __name__ == "__main__":
    main()
