"""Read four TFT screenshots with the opt-in CYD_FACE_TEST firmware."""
import time
from pathlib import Path
import serial

port = serial.Serial(baudrate=115200, timeout=1)
port.port = "/dev/ttyUSB0"
port.dtr = port.rts = False
port.open()
port.rts = True
time.sleep(0.15)
port.rts = False
time.sleep(9)
port.reset_input_buffer()
port.write(b"V")
port.flush()
time.sleep(0.05)
port.baudrate = 921600
port.timeout = 6
for name in ["classic", "menu", "blue", "weather"]:
    header = port.read_until(b"LCD ")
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
