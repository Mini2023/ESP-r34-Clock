"""PlatformIO pre-build hook. No npm, CDN or separate filesystem image."""
Import("env")
from pathlib import Path
import gzip
import re
import secrets

root = Path(env["PROJECT_DIR"])
out = Path(env.subst("$BUILD_DIR")) / "generated"
out.mkdir(parents=True, exist_ok=True)
env.Append(CPPPATH=[str(out)])
secret = root / ".secrets" / "ap-password.txt"
if not secret.exists():
    secret.parent.mkdir(exist_ok=True, mode=0o700)
    alphabet = "23456789abcdefghjkmnpqrstuvwxyzABCDEFGHJKLMNPQRSTUVWXYZ"
    with secret.open("x") as f:
        secret.chmod(0o600)
        f.write("".join(secrets.choice(alphabet) for _ in range(14)) + "\n")
key = secret.read_text().strip()
if not re.fullmatch(r"[a-zA-Z0-9._-]{12,63}", key):
    raise ValueError("Invalid AP key in .secrets/ap-password.txt")

def write_if_changed(dest, text):
    if not dest.exists() or dest.read_text() != text:
        dest.write_text(text)

write_if_changed(out / "access.h", '#pragma once\nconstexpr char AccessKey[] = "' + key + '";\n')
data = ["#pragma once"]
for name, filename in [("Page", "index.html"), ("Css", "style.css"), ("App", "app.js"), ("Faces","faces.js"), ("Actors","actors.js"),
                       ("Codec", "codec.js"), ("Font", "sans.woff"), ("License", "FONT-LICENSE.txt")]:
    buf = (root / "web" / filename).read_bytes()
    if name != "Font":
        buf = gzip.compress(buf, compresslevel=9, mtime=0)
    data.append("static const unsigned char " + name + "[] = {")
    for p in range(0, len(buf), 32):
        data.append(",".join(str(x) for x in buf[p:p+32]) + ",")
    data.append("};")
write_if_changed(out / "assets.h", "\n".join(data) + "\n")

# Development-only hardware test includes browser-generated binary fixtures.
import os
if os.getenv("CYD_FACE_TEST") == "1":
    env.Append(CPPDEFINES=["CYD_FACE_TEST"])
elif os.getenv("CYD_SELFTEST") == "1":
    samples = []
    for name, file in [("photo", "test.jpeg"), ("stillImage", "test.png"),
                       ("animation", "upload"), ("broken", "upload")]:
        packed = bytearray((root / ".test-output" / (file + ".cyd")).read_bytes())
        if name == "broken":
            packed[4] ^= 0x80
        samples.append("const uint8_t " + name + "[]={" + ",".join(map(str,packed)) + "};")
    write_if_changed(out / "samples.h", "\n".join(samples))
    env.Append(CPPDEFINES=["CYD_SELFTEST"])

# Trust anchor for the fixed Open-Meteo hosts. No user-controlled URLs.
ca = (root / "certs" / "ISRG_Root_X1.pem").read_text()
write_if_changed(out / "weather_ca.h", 'constexpr char WeatherCA[] = R"PEM(' + ca + ')PEM";\n')

# Prepare compact indexed pixel art from the same source used by the browser.
import json
art = json.loads((root / "web/actors.js").read_text().split("export const actors = ")[1])
digits = [[int(row,2) for row in d] for d in art["digits"]]
cpp = "const uint8_t Digits[10][7] = " + json.dumps(digits).replace("[", "{").replace("]", "}") + ";\n"
signs = (root / "web/signs.bin").read_bytes()
for i in range(14):
    start = int.from_bytes(signs[4*i:4*i+4], "little")
    assert start >= 56 and start + 594 < len(signs)
    for y in range(112):
        idx = start + 258 + 3*y
        off = start + int.from_bytes(signs[idx:idx+2], "little")
        assert off + signs[off] < len(signs) and signs[idx+2]+signs[off]<=48
cpp += "const uint8_t modes::SignTiles[] = {\n"
for p in range(0, len(signs), 32):
    cpp += ",".join(map(str, signs[p:p+32])) + ",\n"
cpp += "};\nconst size_t modes::SignBytes = sizeof modes::SignTiles;\n"
write_if_changed(out / "actors.h", cpp)
