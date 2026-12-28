"""Read TFT screenshots with the opt-in CYD_FACE_TEST firmware."""
import time
import sys
from pathlib import Path
import serial

port = serial.Serial(baudrate=115200, timeout=1)
port.port = "/dev/ttyUSB0"
port.dtr = port.rts = False
port.open()
port.rts = True
time.sleep(0.15)
port.rts = False
if "--spotify" in sys.argv:
    deadline = time.monotonic() + 70
    while time.monotonic() < deadline:
        line = port.readline()
        if b"[spotify-test]" in line or b"[data]" in line:
            print(line.decode(errors="replace").strip(), flush=True)
        if b"[spotify-test] TLS" in line:
            break
else:
    time.sleep(9)
port.reset_input_buffer()
port.write(b"V")
port.flush()
time.sleep(0.05)
port.baudrate = 921600
port.timeout = 15
names = [
    "classic", "menu", "welcome", "grid", "evening", "dawn", "day", "dusk", "night",
    "coast-portrait", "grid-portrait", "join", "network", "network-portrait", "blue",
    "aurora", "campus", "white", "dual", "ram", "max", "timer-menu", "progress",
    "design", "finish", "weather", "portrait",
]
if "--spotify" in sys.argv:
    names = ["spotify-grid", "spotify-cover", "spotify-figures", "spotify-vertical", "spotify-menu"]
for name in names:
    header = port.read_until(b"LCD ")
    if b"[spotify-test]" in header:
        print(header.split(b"[spotify-test]")[-1].split(b"\n")[0].decode(errors="replace"))
    if not header.endswith(b"LCD "):
        raise RuntimeError("No TFT readback")
    label, w, h = port.readline().decode().split()
    if name != label or int(w) * int(h) != 76800:
        raise ValueError(label)
    rgb = port.read(int(w) * int(h) * 3)
    if len(rgb) != 230400 or port.readline().strip():
        raise ValueError('Incomplete TFT frame')
    Path(".test-output", f"tft-{name}.ppm").write_bytes(f"P6\n{w} {h}\n255\n".encode() + rgb)
    print(f"TFT {label} {w}x{h}", flush=True)
if port.readline().strip() != b"DONE":
    raise ValueError("Incomplete capture")
port.close()
