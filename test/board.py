#!/usr/bin/env python3
"""Take the same tour as run.py on the real board, by pressing its button over USB.

    pio run -e board_test -t upload
    python test/board.py [--port COM3] [--log FILE] [--stay 3]

Needs pyserial. Prints what the board says, with the time in seconds, and the steps
of the tour. Fails if the board restarted, the sound was interrupted, a transfer was lost, or the
GPU was reset.
"""
import argparse, re, sys, time
import serial, serial.tools.list_ports

ap = argparse.ArgumentParser()
ap.add_argument("--port")
ap.add_argument("--log")
ap.add_argument("--stay", type=float, default=3, help="seconds to watch each graphic demo")
ap.add_argument("--only", help="only this tab: controls, editor, demo, system or game")
a = ap.parse_args()

ESPRESSIF = 0x303A
port = a.port or next((p.device for p in serial.tools.list_ports.comports() if p.vid == ESPRESSIF), None)
if not port:
    sys.exit("no ESP32-S3 found")
out = open(a.log, "w", encoding="utf8") if a.log else None
start = time.time()
lines, rest = [], b""


def say(text):
    line = f"{time.time() - start:8.3f} {text}"
    print(line, flush=True)
    if out:
        print(line, file=out, flush=True)
    lines.append(text)


s = serial.Serial(timeout=0.01)
s.port, s.baudrate = port, 115200
s.rts = False  # RTS without DTR resets the ESP32, for example when the port is closed
s.open()


def run(seconds):
    global rest
    end = time.time() + seconds
    while time.time() < end:
        rest += s.read(4096)
        *whole, rest = rest.split(b"\n")
        for text in whole:
            say(text.decode("utf8", "replace").rstrip())


def press(seconds=0.06):
    s.write(b"\1"); run(seconds)
    s.write(b"\2"); run(0.05)


def click(): press(); run(0.45)
def twice(): press(); press(); run(0.45)
def show(name, stay=1.0): say("STEP " + name); run(stay)


def next_tab(name):
    say("STEP to " + name)
    press(0.9); run(0.6)
    show(name)


def dashboard():
    show("dashboard")
    click(); show("dashboard running", 2)
    twice(); click(); show("dashboard mode")
    s.write(b'{"time": "07:08:09", "date": "2027-01-02"}\n'); show("dashboard toast", 3)


def controls():
    click(); show("controls light")
    twice(); click(); show("controls audio", 3)
    twice(); show("controls slider")
    twice(); click(); show("controls dark")


def editor():
    s.write(b"Hello from the serial port!\rA second line\x1b[D\x1b[D\x1b[D\x1b[Dnew \b"); show("editor text")


def demo():
    for i, name in enumerate(("water", "pipes", "landscape", "raytracer")):
        for _ in range(i):
            twice()
        click(); show(name, a.stay)
        click(); show(name + " clicked", a.stay)
        twice(); show("menu")


def system(): run(1)


def game():
    click()
    for _ in range(8):
        press(0.04); run(0.35)
    show("game over", 3)


run(1.5)
tabs = [("", dashboard), ("controls", controls), ("editor", editor), ("demo", demo), ("system", system), ("game", game)]
for name, steps in tabs:
    if name:
        next_tab(name)
    if not a.only or a.only == name:
        steps()
next_tab("dashboard")

reports = [m for m in (re.search(r"silences (\d+), .*lost (\d+), restarts (\d+)", t) for t in lines) if m]
bad = [t for t in lines if "ESP-ROM" in t or "Guru" in t or "ERROR" in t]
if not reports:
    bad.append("no reports: is the board_test program on the board?")
elif reports[-1].groups() != reports[0].groups():
    bad.append("interrupted sound, lost transfers or GPU restarts")
print("\n".join(bad) or "PASS")
sys.exit(bool(bad))
