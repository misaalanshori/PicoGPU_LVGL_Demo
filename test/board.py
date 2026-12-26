#!/usr/bin/env python3
"""Open every app on the real board, by pressing its button over USB.

    pio run -e board_test -t upload
    python test/board.py [--port COM3] [--log FILE] [--stay 1]

Needs pyserial. Prints what the board says, with the time in seconds, and the steps of
the tour. Fails if an app did not open, the board restarted, the sound was interrupted,
a transfer was lost, or the GPU was reset.
"""
import argparse, pathlib, re, sys, time
import serial, serial.tools.list_ports

ap = argparse.ArgumentParser()
ap.add_argument("--port")
ap.add_argument("--log")
ap.add_argument("--stay", type=float, default=1, help="seconds in each app")
ap.add_argument("--skip-lab", action="store_true")
a = ap.parse_args()

# The apps in the order of the button
source = (pathlib.Path(__file__).resolve().parent.parent / "src/apps.c").read_text(encoding="utf8")
HOME = re.findall(r'^    \{ "(\w+)"', source, re.M)
LAB = re.findall(r'^    SCENE\(\d+, +"(\w+)"', source, re.M)
screens = (pathlib.Path(__file__).resolve().parent.parent / "src/scenes/screens.cpp").read_text(encoding="utf8")
SCREENS = len(re.findall(r"\{ GPU_PROFILE_", screens))

ESPRESSIF = 0x303A
port = a.port or next((p.device for p in serial.tools.list_ports.comports() if p.vid == ESPRESSIF), None)
if not port:
    sys.exit("no ESP32-S3 found")
out = open(a.log, "w", encoding="utf8") if a.log else None
start = time.time()
lines, rest, problems = [], b"", []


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


def press(seconds):
    s.write(b"\1"); run(seconds)
    s.write(b"\2"); run(0.06)


def click(times=1):
    for _ in range(times):
        press(0.05)


def hold(): press(0.7); run(0.4)
def go_home(): press(1.5); run(0.5)


def expect(app):
    run(0.2)
    for _ in range(15):          # a busy PC gets the messages later
        opened = [t.split()[1] for t in lines if t.startswith("[app] ")]
        if opened and opened[-1] == app:
            break
        run(0.1)
    else:
        problems.append(f"{app} did not open")
    say(f"STEP {app}")


run(1)
go_home()                       # if an app is open
go_home()                       # from the lab
hold()                          # opens what is selected; back home that app is selected
opened = [t.split()[1] for t in lines if t.startswith("[app] ")][-1]
at = HOME.index(opened) if opened in HOME else 0
for i in range(len(HOME)):
    app = HOME[(at + i) % len(HOME)]
    if i:
        click(); hold()
    if app == "slideshow":
        run(1)
        expect("boot")
        hold()                  # goes back home, where the lab is selected now
        click()
        continue
    expect(app)
    click(2); run(a.stay)
    if app == "screens":
        for _ in range(SCREENS):
            click(); run(a.stay)
    if app == "lab" and not a.skip_lab:
        click(len(LAB) + 1 - 2)  # round to the first one: the way back is selected too
        hold(); expect(LAB[0])
        for demo in LAB[1:]:
            run(a.stay); click(); expect(demo)
        run(a.stay)
        hold(); expect("lab")
    if app in ("flappy", "water", "pipes", "landscape", "raytracer", "notes", "help", "system"):
        hold()                  # nothing to select there: back
    else:
        go_home()
    expect("home")

numbers = [m.groups() for m in (re.search(r"silences (\d+), .*lost (\d+), restarts (\d+)", t) for t in lines) if m]
problems += [t for t in lines if "ESP-ROM" in t or "Guru" in t or "[main] ERROR" in t or "FAIL" in t]
if not numbers:
    problems.append("no reports: is the board_test program on the board?")
elif numbers[-1][1:] != numbers[0][1:]:
    problems.append("lost transfers or GPU restarts")
# The count starts again with each profile
if any(int(b[0]) > int(a_[0]) for a_, b in zip(numbers, numbers[1:])):
    problems.append("the sound was interrupted")
print("\n".join(problems) or "PASS")
sys.exit(bool(problems))
