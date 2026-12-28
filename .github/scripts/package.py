"""Verify the public cyd build and stage only the intended downloads and Pages files."""
import csv
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys

build = Path(".pio/build/cyd")
packages = Path(os.environ.get("PLATFORMIO_CORE_DIR", Path.home() / ".platformio")) / "packages"
release = Path("dist/release")
pages = Path("dist/pages")
tag = sys.argv[1]
if not re.fullmatch(r"v[0-9A-Za-z][0-9A-Za-z._+-]*", tag):
    sys.exit("Expected a filename-safe release tag starting with v")
if os.path.lexists(".secrets") or 'InitialKey[] = ""' not in (build / "generated/unit.h").read_text():
    sys.exit("Refusing to package a build with private credentials")

with open("partitions.csv", newline="") as table:
    layout = {
        name: (int(offset, 0), int(size, 0))
        for name, kind, subtype, offset, size, *_ in csv.reader(
            (line for line in table if line.strip() and not line.lstrip().startswith("#")),
            skipinitialspace=True,
        )
    }

app, limit = layout["app0"]
size = (build / "firmware.bin").stat().st_size
print(f"firmware.bin: {size:,} / {limit:,} bytes ({size / limit:.2%}), {limit-size:,} bytes free")
if not 0 < size <= limit:
    sys.exit("firmware.bin does not fit the application partition")

manifest = json.loads(Path("flasher/manifest.json").read_text())
board, = manifest["builds"]
parts = board["parts"]
offsets = {
    "bootloader.bin": 0x1000,
    "partitions.bin": 0x8000,
    "boot_app0.bin": layout["otadata"][0],
    "firmware.bin": app,
}
if board["chipFamily"] != "ESP32" or not manifest.get("new_install_prompt_erase"):
    sys.exit("Expected an ESP32 installer with an explicit erase choice")
if parts != [{"path": name, "offset": offset} for name, offset in offsets.items()]:
    sys.exit("Installer parts do not match the CYD flash layout")

# Staging directories must be new so stale releases or private files cannot leak.
release.mkdir(parents=True)
pages.mkdir(parents=True)
for name in offsets:
    source = build / name
    if name == "boot_app0.bin":
        source = packages / "framework-arduinoespressif32/tools/partitions" / name
    shutil.copyfile(source, release / name)

# ESP Web Tools writes each part as-is. Ensure its bootloader already matches
# the ESP32 DIO, 40 MHz, 4 MiB header written by esptool for the merged image.
ends = [offsets["partitions.bin"], layout["nvs"][0], app, layout["spiffs"][0]]
for (name, start), end in zip(offsets.items(), ends):
    if not 0 < (release / name).stat().st_size <= end - start:
        sys.exit(f"{name} is empty or overlaps the next flash region")
merged = release / f"ESP-r34-Clock-{tag}-merged.bin"
subprocess.run([
    sys.executable, packages / "tool-esptoolpy/esptool.py", "--chip", "esp32", "merge_bin",
    "--target-offset", "0x0", "--flash_mode", "dio", "--flash_freq", "40m", "--flash_size", "4MB",
    "-o", merged, *(arg for name, start in offsets.items() for arg in (hex(start), release / name)),
], check=True)
image = merged.read_bytes()
for name, start in offsets.items():
    if not image.startswith((release / name).read_bytes(), start):
        sys.exit(f"Merged and browser images differ at {name}")
if len(image) != app + size:
    sys.exit("Unexpected merged image length")

with (release / "checksums.sha256").open("w") as checksums:
    for binary in sorted(release.glob("*.bin")):
        print(hashlib.sha256(binary.read_bytes()).hexdigest(), binary.name, sep="  ", file=checksums)

# Version the binary URLs so a browser cannot reuse a previous release's parts.
manifest["version"] = tag[1:]
(pages / tag).mkdir()
for part in parts:
    name = part["path"]
    shutil.copyfile(release / name, pages / tag / name)
    part["path"] = f"{tag}/{name}"
(pages / "manifest.json").write_text(json.dumps(manifest, indent=2) + "\n")
for path in ("flasher/index.html", "flasher/style.css", "docs/readme/hafennacht.png"):
    shutil.copy(path, pages)

changelog = Path("CHANGELOG.md").read_text()
entry = re.search(rf"^## {re.escape(tag)}\n(.*?)(?=^## |\Z)", changelog, re.M | re.S)
notes = entry[1].strip() + "\n\n" if entry else ""
notes += f"""[Install in Chrome or Edge](https://mini2023.github.io/ESP-r34-Clock/) · ESP32-2432S028R (4 MiB)

**Updating?** Leave **Erase device** unchecked to keep settings and media. Never run `uploadfs`.
The four separate images go at bootloader `0x1000`, partitions `0x8000`, boot_app0 `0xE000` and firmware `0x10000`.
Use `{merged.name}` at `0x0` only for a fresh installation. Its padding overwrites NVS, including Wi-Fi settings and the device password.

Verify all five downloads with `sha256sum -c checksums.sha256`.
"""
(release / "notes.md").write_text(notes)
