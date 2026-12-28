#!/usr/bin/env python3
"""Stream integer CPU, RAM and optional GPU utilization to the CYD USB face at 115200 baud."""
import argparse
from pathlib import Path
import time
import shutil
import subprocess


def linux_cpu():
    # guest and guest_nice are already included in user and nice.
    ticks = list(map(int, Path("/proc/stat").read_text().splitlines()[0].split()[1:9]))
    return sum(ticks), sum(ticks[3:5])


def samples():
    if Path("/proc/stat").is_file() and Path("/proc/meminfo").is_file():
        last, idle = linux_cpu()
        while True:
            time.sleep(1)
            total, wait = linux_cpu()
            mem = {line.split(":")[0]: int(line.split()[1])
                   for line in Path("/proc/meminfo").read_text().splitlines()
                   if line.startswith(("MemTotal:", "MemAvailable:"))}
            if total > last:
                yield 100 * (1 - (wait - idle) / (total - last)), 100 * (1 - mem["MemAvailable"] / mem["MemTotal"])
            last, idle = total, wait
    else:
        import psutil
        while True:
            yield psutil.cpu_percent(interval=1), psutil.virtual_memory().percent


def gpu_reader():
    """Use a driver-provided busy percentage. Memory usage is a different metric."""
    nvidia = shutil.which("nvidia-smi")
    sensors = sorted(Path("/sys/class/drm").glob("card[0-9]*/device/gpu_busy_percent"))

    def read():
        if nvidia:
            try:
                raw = subprocess.check_output(
                    [nvidia, "-i", "0", "--query-gpu=utilization.gpu",
                     "--format=csv,noheader,nounits"],
                    stderr=subprocess.DEVNULL, timeout=0.8,
                )
                value = int(raw)
                if 0 <= value <= 100:
                    return value
            except (OSError, ValueError, subprocess.SubprocessError):
                pass
        for sensor in sensors:
            try:
                value = int(sensor.read_text())
                if 0 <= value <= 100:
                    return value
            except (OSError, ValueError):
                pass
        return None

    return read


def packet(cpu, ram, gpu=None):
    values = (cpu, ram) if gpu is None else (cpu, ram, gpu)
    line = " ".join(str(max(0, min(100, round(v)))) for v in values)
    return f"CYD {line}\n".encode("ascii")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("port", help="e.g. /dev/ttyUSB0 or COM3")
    args = parser.parse_args()
    gpu = gpu_reader()
    import serial
    with serial.Serial(port=None, baudrate=115200, write_timeout=2) as port:
        port.dtr = port.rts = False
        port.port = args.port
        port.open()
        for cpu, ram in samples():
            port.write(packet(cpu, ram, gpu()))


if __name__ == "__main__":
    try:
        main()
    except KeyboardInterrupt:
        pass
    except (OSError, ImportError) as error:
        raise SystemExit(str(error))
