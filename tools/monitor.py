"""Finite 115200 baud capture. Opening the serial port can reset a CH340 board."""
import argparse
import time
import serial

parser = argparse.ArgumentParser()
parser.add_argument("--seconds", type=int, default=14)
group = parser.add_mutually_exclusive_group()
group.add_argument("--test", action="store_true")
group.add_argument("--modes", action="store_true")
parser.add_argument("--reset", action="store_true")
args = parser.parse_args()
port = serial.Serial(baudrate=115200, timeout=0.25)
port.port = "/dev/ttyUSB0"
port.dtr = port.rts = False
port.open()
if args.reset:
    port.rts = True
    time.sleep(0.15)
    port.rts = False
start = time.monotonic()
while time.monotonic() - start < args.seconds:
    if args.test and time.monotonic() - start > 6:
        port.write(b"T")
        args.test = False
    if args.modes and time.monotonic() - start > 10:
        port.write(f"D{int(time.time())}\n".encode())
        args.modes = False
    data = port.readline()
    if data:
        print(data.decode(errors="replace").rstrip(), flush=True)
port.close()
