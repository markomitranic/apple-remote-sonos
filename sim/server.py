#!/usr/bin/env python3
"""
Apple Remote simulator.

Builds the real firmware for this Mac, then serves a web remote at
http://localhost:8765. Button presses become Apple IR frames on the firmware's
stdin, the firmware talks to Sonos, and its serial output streams back to the page.

    python3 sim/server.py          drives the Sonos in firmware settings.h
    python3 sim/server.py --fake   drives a fake Sonos that lives in this process
    python3 sim/server.py --fake --lag 3   the fake takes 3 seconds to apply each change
"""

import argparse
import collections
import json
import os
import pathlib
import queue
import re
import subprocess
import threading
import time
import urllib.request
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

ROOT = pathlib.Path(__file__).resolve().parent.parent
SIM = ROOT / "sim"
FIRMWARE = ROOT / "firmware" / "AppleRemoteSonos"
BINARY = SIM / "build" / "remote-sim"

PORT = 8765
FAKE_PORT = 14000
REPEAT_EVERY_S = 0.108

BUTTONS = {
    "menu": [0x01],
    "center": [0x2E, 0x02],
    "play": [0x2F, 0x02],
    "next": [0x03],
    "previous": [0x04],
    "up": [0x05],
    "down": [0x06],
}


def build():
    """Compiles the firmware with the host fakes. Raises when the compiler fails."""
    BINARY.parent.mkdir(exist_ok=True)
    subprocess.run(
        ["c++", "-std=c++20", "-Wall", "-Wextra", "-I", str(SIM / "fakes"), str(SIM / "main.cpp"), "-lcurl", "-o", str(BINARY)],
        check=True,
    )


def sonos_ip():
    """Reads SONOS_IP from the firmware settings, so the simulator and the board agree."""
    settings = FIRMWARE / "settings.h"
    if not settings.exists():
        raise SystemExit("Copy firmware/AppleRemoteSonos/settings.example.h to settings.h and set SONOS_IP.")
    return re.search(r'SONOS_IP\s*=\s*"([^"]+)"', settings.read_text()).group(1)


class Feed:
    """Fans out events to every open page, replaying recent serial output and the last speaker state to new ones."""

    def __init__(self):
        self.listeners = []
        self.serial = collections.deque(maxlen=200)
        self.sonos = None
        self.lock = threading.Lock()

    def subscribe(self):
        inbox = queue.Queue()
        with self.lock:
            for line in self.serial:
                inbox.put(("serial", line))
            if self.sonos:
                inbox.put(("sonos", self.sonos))
            self.listeners.append(inbox)
        return inbox

    def unsubscribe(self, inbox):
        with self.lock:
            self.listeners.remove(inbox)

    def publish(self, kind, data):
        with self.lock:
            if kind == "serial":
                self.serial.append(data)
            else:
                self.sonos = data
            for inbox in self.listeners:
                inbox.put((kind, data))


class Remote:
    """Runs the firmware and plays the Apple Remote's IR timing into it."""

    def __init__(self, feed, env):
        self.feed = feed
        self.lock = threading.Lock()
        self.held = None
        self.firmware = subprocess.Popen(
            [str(BINARY)], stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, bufsize=1, env=env
        )
        threading.Thread(target=self.relay_serial, daemon=True).start()
        threading.Thread(target=self.repeat_while_held, daemon=True).start()

    def relay_serial(self):
        for line in self.firmware.stdout:
            self.feed.publish("serial", serial_line(line.rstrip("\n")))
        self.feed.publish("serial", serial_line("Firmware stopped"))

    def send(self, line):
        with self.lock:
            self.firmware.stdin.write(line + "\n")
            self.firmware.stdin.flush()

    def down(self, button):
        if button not in BUTTONS or self.held:
            return
        self.held = button
        for command in BUTTONS[button]:
            self.send(f"frame {command << 1:02X}")

    def up(self):
        self.held = None

    def repeat_while_held(self):
        while True:
            time.sleep(REPEAT_EVERY_S)
            if self.held:
                self.send("repeat")


def serial_line(text):
    return json.dumps({"at": time.strftime("%H:%M:%S"), "text": text})


def soap(host, service, action, args=""):
    """Sends one read-only UPnP call and returns the response text, or None when unreachable."""
    kind = f"urn:schemas-upnp-org:service:{service}:1"
    body = (
        '<?xml version="1.0"?><s:Envelope xmlns:s="http://schemas.xmlsoap.org/soap/envelope/" '
        's:encodingStyle="http://schemas.xmlsoap.org/soap/encoding/"><s:Body>'
        f'<u:{action} xmlns:u="{kind}"><InstanceID>0</InstanceID>{args}</u:{action}></s:Body></s:Envelope>'
    )
    request = urllib.request.Request(
        f"http://{host}/MediaRenderer/{service}/Control",
        data=body.encode(),
        headers={"Content-Type": 'text/xml; charset="utf-8"', "SOAPACTION": f'"{kind}#{action}"'},
    )
    try:
        with urllib.request.urlopen(request, timeout=4) as response:
            return response.read().decode()
    except OSError:
        return None


def tag(xml, name):
    match = re.search(f"<{name}>([^<]*)</{name}>", xml or "")
    return match.group(1) if match else None


def room_name(host):
    try:
        with urllib.request.urlopen(f"http://{host}/xml/device_description.xml", timeout=4) as response:
            return tag(response.read().decode(), "roomName")
    except OSError:
        return None


def watch_sonos(feed, host, label):
    """Polls volume, mute and playback once a second, read-only, and publishes changes."""
    last = None
    while True:
        volume = tag(soap(host, "RenderingControl", "GetVolume", "<Channel>Master</Channel>"), "CurrentVolume")
        muted = tag(soap(host, "RenderingControl", "GetMute", "<Channel>Master</Channel>"), "CurrentMute")
        playback = tag(soap(host, "AVTransport", "GetTransportInfo"), "CurrentTransportState")

        state = {
            "label": label,
            "online": volume is not None,
            "volume": int(volume) if volume else None,
            "muted": muted == "1",
            "playback": playback,
        }
        if state != last:
            feed.publish("sonos", json.dumps(state))
            last = state
        time.sleep(1)


class FakeSonos(BaseHTTPRequestHandler):
    """A speaker that only keeps volume, mute and playback in memory. Changes take `lag` seconds, reads are instant."""

    state = {"volume": 18, "muted": False, "playing": False}
    lag = 0.0

    def do_POST(self):
        action = self.headers.get("SOAPACTION", "").strip('"').split("#")[-1]
        body = self.rfile.read(int(self.headers.get("Content-Length", 0))).decode()
        state = FakeSonos.state
        reply = ""

        if not action.startswith("Get"):
            time.sleep(FakeSonos.lag)

        if action == "SetRelativeVolume":
            state["volume"] = max(0, min(100, state["volume"] + int(tag(body, "Adjustment"))))
            reply = f"<NewVolume>{state['volume']}</NewVolume>"
        elif action == "GetVolume":
            reply = f"<CurrentVolume>{state['volume']}</CurrentVolume>"
        elif action == "GetMute":
            reply = f"<CurrentMute>{int(state['muted'])}</CurrentMute>"
        elif action == "SetMute":
            state["muted"] = tag(body, "DesiredMute") == "1"
        elif action == "GetTransportInfo":
            reply = f"<CurrentTransportState>{'PLAYING' if state['playing'] else 'PAUSED_PLAYBACK'}</CurrentTransportState>"
        elif action in ("Play", "Pause"):
            state["playing"] = action == "Play"

        envelope = f'<s:Envelope xmlns:s="http://schemas.xmlsoap.org/soap/envelope/"><s:Body><u:{action}Response>{reply}</u:{action}Response></s:Body></s:Envelope>'
        self.send_response(200)
        self.send_header("Content-Type", "text/xml")
        self.end_headers()
        self.wfile.write(envelope.encode())

    def log_message(self, *args):
        pass


def page_handler(feed, remote):
    class Page(BaseHTTPRequestHandler):
        def do_GET(self):
            if self.path == "/":
                self.reply(200, "text/html; charset=utf-8", (SIM / "remote.html").read_bytes())
            elif self.path == "/events":
                self.stream()
            else:
                self.reply(404, "text/plain", b"Not found")

        def do_POST(self):
            if self.path != "/button":
                return self.reply(404, "text/plain", b"Not found")
            press = json.loads(self.rfile.read(int(self.headers.get("Content-Length", 0))))
            if press.get("phase") == "down":
                remote.down(press.get("button"))
            else:
                remote.up()
            self.reply(204, "text/plain", b"")

        def stream(self):
            self.send_response(200)
            self.send_header("Content-Type", "text/event-stream")
            self.send_header("Cache-Control", "no-cache")
            self.end_headers()
            inbox = feed.subscribe()
            try:
                while True:
                    try:
                        kind, data = inbox.get(timeout=15)
                        self.wfile.write(f"event: {kind}\ndata: {data}\n\n".encode())
                    except queue.Empty:
                        self.wfile.write(b": still here\n\n")
                    self.wfile.flush()
            except OSError:
                pass
            finally:
                feed.unsubscribe(inbox)

        def reply(self, status, kind, body):
            self.send_response(status)
            self.send_header("Content-Type", kind)
            self.end_headers()
            self.wfile.write(body)

        def log_message(self, *args):
            pass

    return Page


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--fake", action="store_true", help="use a fake Sonos instead of the real one")
    parser.add_argument("--lag", type=float, default=0, help="seconds the fake Sonos takes to apply each change")
    parser.add_argument("--port", type=int, default=PORT)
    options = parser.parse_args()

    build()
    feed = Feed()
    env = dict(os.environ)

    if options.fake:
        host = f"127.0.0.1:{FAKE_PORT}"
        label = "Fake Sonos"
        FakeSonos.lag = options.lag
        env["SIM_SONOS_HOST"] = host
        fake = ThreadingHTTPServer(("127.0.0.1", FAKE_PORT), FakeSonos)
        threading.Thread(target=fake.serve_forever, daemon=True).start()
    else:
        ip = sonos_ip()
        host = f"{ip}:1400"
        label = f"{room_name(host) or 'Sonos'} · {ip}"

    remote = Remote(feed, env)
    threading.Thread(target=watch_sonos, args=(feed, host, label), daemon=True).start()

    server = ThreadingHTTPServer(("127.0.0.1", options.port), page_handler(feed, remote))
    print(f"Remote at http://localhost:{options.port}, driving {label}")
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        pass
    finally:
        remote.firmware.kill()


if __name__ == "__main__":
    main()
