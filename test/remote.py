#!/usr/bin/env python3
"""A page that no longer listens must not hold up the web remote.

    python test/remote.py [picogpu.local] [--drop]

A phone that goes to sleep or leaves the Wi-Fi stays connected as far as the board
knows. This opens such a connection next to an ordinary one, changes the state until
nothing more fits into the first, and then measures how long the board takes to answer.
Nothing on the screen changes.

--drop, with the board_test program: also makes the board lose the Wi-Fi in a way that
the library does not recover from. It has to be back within half a minute.
"""
import base64, os, socket, sys, time, urllib.request

names = [a for a in sys.argv[1:] if a != "--drop"]
host = socket.gethostbyname(names[0] if names else "picogpu.local")


def open_page(buffer=None):
    s = socket.socket()
    if buffer:
        s.setsockopt(socket.SOL_SOCKET, socket.SO_RCVBUF, buffer)
    s.settimeout(8)
    s.connect((host, 80))
    key = base64.b64encode(os.urandom(16)).decode()
    s.send((f"GET /ws HTTP/1.1\r\nHost: {host}\r\nUpgrade: websocket\r\nConnection: Upgrade\r\n"
            f"Sec-WebSocket-Key: {key}\r\nSec-WebSocket-Version: 13\r\n\r\n").encode())
    return s


def command(s, text):
    mask = os.urandom(4)
    s.send(bytes([0x81, 0x80 | len(text)]) + mask + bytes(c ^ mask[i % 4] for i, c in enumerate(text.encode())))


deaf = open_page(1024)
page = open_page()
answers = b""
page.settimeout(0.05)
for _ in range(200):
    command(page, "state")
    try:
        answers += page.recv(65536)
    except TimeoutError:
        pass
print(f"{answers.count(b'{')} answers to 200 questions")

slowest = 0
for _ in range(8):
    start = time.time()
    try:
        urllib.request.urlopen(f"http://{host}/api/state", timeout=6).read()
    except OSError as e:
        print(f"no answer: {e}")
    slowest = max(slowest, time.time() - start)
    command(page, "state")
    time.sleep(0.1)
print(f"slowest answer: {slowest:.2f} s")
if slowest >= 1:
    sys.exit("FAIL: a page that does not listen holds up the board")

if "--drop" in sys.argv:
    def answers():
        try:
            return bool(urllib.request.urlopen(f"http://{host}/api/state", timeout=1).read())
        except OSError:
            return False

    command(page, "wifi drop")
    start = time.time()
    time.sleep(3)
    if answers():
        sys.exit("FAIL: still there; is the board_test program on the board?")
    while not answers():
        if time.time() - start > 40:
            sys.exit("FAIL: does not connect to the Wi-Fi again")
    print(f"back after {time.time() - start:.0f} s")
print("PASS")
