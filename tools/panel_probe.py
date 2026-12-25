"""Read-only LCD probe for ESP32-2432S028R, via esptool 4.x RAM stub.
Only the volatile GPIO configuration is changed. Reset on exit.
"""
from pathlib import Path
import sys
import time

base = Path(__file__).resolve().parents[1] / ".pio-core/packages/tool-esptoolpy"
sys.path[:0] = [str(base), str(base / "_contrib")]
from esptool.targets.esp32 import ESP32ROM

# ESP32 (original), soc/{gpio_reg,io_mux_reg}.h. No writes to flash.
GPIO = 0x3FF44000
MUX = 0x3FF49000
CS, CLK, MOSI, MISO, DC = (1 << n for n in (15, 14, 13, 12, 2))
OUT = CS | CLK | MOSI | DC


def probe(esp):
    def drive(pins):
        esp.write_reg(GPIO + 4, pins, OUT)

    def select_index(index):
        for byte, dc in ((0xd9, 0), (0x10 + index, DC)):
            for bit in range(7, -1, -1):
                value = dc | (MOSI if byte & (1 << bit) else 0)
                drive(value)
                drive(value | CLK)
        drive(CS)

    def read(command, nbits):
        drive(0)
        for bit in range(7, -1, -1):
            value = MOSI if command & (1 << bit) else 0
            drive(value)
            drive(value | CLK)
        result = 0
        for _ in range(nbits):
            drive(DC)
            drive(DC | CLK)
            result = (result << 1) | bool(esp.read_reg(GPIO + 0x3C) & MISO)
        drive(CS)
        return result

    esp.write_reg(GPIO + 0x28, OUT | MISO)
    drive(CS)
    for pin, offset in [(2, 0x40), (12, 0x34), (13, 0x38), (14, 0x30), (15, 0x3c)]:
        esp.write_reg(MUX + offset, (2 << 12) | (1 << 9), (7 << 12) | (1 << 9))
        if pin != 12:
            esp.write_reg(GPIO + 0x530 + 4 * pin, 256)
    esp.write_reg(GPIO + 0x24, OUT)
    time.sleep(0.15)
    for cmd, bits in [(0x04, 25),
                      (0x0A, 8), (0x0C, 8), (0xD3, 32)]:
        result = read(cmd, bits)
        print(f"LCD {cmd:#04x} -> {result:0{bits//4}x}")


    for index in range(4):
        select_index(index)
        print(f"LCD 0xd3[{index}] -> {read(0xd3, 8):02x}")


if __name__ == "__main__":
    rom = ESP32ROM("/dev/ttyUSB0", 115200)
    rom.connect()
    try:
        probe(rom.run_stub())
    finally:
        rom.hard_reset()
