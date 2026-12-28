"""PlatformIO pre-build hook. No npm, CDN or separate filesystem image."""
Import("env")
from pathlib import Path
import gzip
import os
import re
import secrets

root = Path(env["PROJECT_DIR"])
out = Path(env.subst("$BUILD_DIR")) / "generated"
out.mkdir(parents=True, exist_ok=True)
env.Append(CPPPATH=[str(out)])
# Optional separate build credentials per unit. The original single-board
# build keeps its password, including after upgrading firmware.
unit = os.environ.get("CYD_UNIT", "")
if unit and not re.fullmatch(r"[a-zA-Z0-9_-]{1,32}",unit):
    raise ValueError("Invalid CYD_UNIT")
secret = root / ".secrets" / (f"unit-{unit}.txt" if unit else "ap-password.txt")
if not secret.exists():
    secret.parent.mkdir(exist_ok=True, mode=0o700)
    alphabet = "23456789abcdefghjkmnpqrstuvwxyzABCDEFGHJKLMNPQRSTUVWXYZ"
    with secret.open("x") as f:
        secret.chmod(0o600)
        f.write("".join(secrets.choice(alphabet) for _ in range(14)) + "\n")
key = secret.read_text().strip()
if not re.fullmatch(r"[a-zA-Z0-9._-]{12,63}", key):
    raise ValueError("Invalid device password")

def write_if_changed(dest, text):
    if not dest.exists() or dest.read_text() != text:
        dest.write_text(text)

write_if_changed(out / "access.h", '#pragma once\nconstexpr char AccessKey[] = "' + key + '";\n')
# TFT readback builds need extra flash for test code and samples. Use the
# system font in those builds only. The production dashboard retains its WOFF.
readback = any(os.getenv(flag) == "1" for flag in ("CYD_FACE_TEST", "CYD_SPOTIFY_TEST"))
data = ["#pragma once"]
for name, filename in [("Page", "index.html"), ("Css", "style.css"), ("App", "app.js"), ("Faces","faces.js"), ("Actors","actors.js"),
                       ("HomeAssistant","cyd.yaml"), ("Codec", "codec.js"), ("Font", "sans.woff"), ("License", "FONT-LICENSE.txt")]:
    buf = (root / "web" / filename).read_bytes()
    if readback and name == "Font":
        buf = b""
    if readback and name == "Css":
        buf = buf.split(b"\n", 1)[1]
    if name != "Font":
        buf = gzip.compress(buf, compresslevel=9, mtime=0)
    data.append("static const unsigned char " + name + "[] = {")
    for p in range(0, len(buf), 32):
        data.append(",".join(str(x) for x in buf[p:p+32]) + ",")
    data.append("};")
write_if_changed(out / "assets.h", "\n".join(data) + "\n")

# Development-only hardware test includes browser-generated binary fixtures.
if os.getenv("CYD_SPOTIFY_TEST") == "1":
    env.Append(CPPDEFINES=["CYD_FACE_TEST", "CYD_SPOTIFY_TEST"])
    jpeg = (root / ".test-output/spotify.jpg").read_bytes()
    write_if_changed(out / "test_art.h", "const uint8_t TestArt[]={" + ",".join(map(str, jpeg)) + "};\n")
elif os.getenv("CYD_FACE_TEST") == "1":
    env.Append(CPPDEFINES=["CYD_FACE_TEST"])
elif os.getenv("CYD_SELFTEST") == "1":
    samples = []
    for name, file in [("photo", "test.jpeg"), ("stillImage", "test.png"),
                       ("animation", "upload")]:
        packed = bytearray((root / ".test-output" / (file + ".cyd")).read_bytes())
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
import runpy
atlas = runpy.run_path(str(root / "tools/characters.py"))["atlas"]
signs = atlas((root / "web/signs.bin").read_bytes())
signs += runpy.run_path(str(root / "tools/harbor.py"))["encode"]()
(out / "atlas.bin").write_bytes(signs)
cpp += "const uint8_t modes::SignTiles[] = {\n"
for p in range(0, len(signs), 32):
    cpp += ",".join(map(str, signs[p:p+32])) + ",\n"
cpp += "};\nconst size_t modes::SignBytes = sizeof modes::SignTiles;\n"
write_if_changed(out / "actors.h", cpp)

# TLS roots for the fixed counter endpoints, grouped to bound mbedTLS RAM.
roots = {"Github": ["ISRG_Root_X1", "ISRG_Root_X2"],
         "Bitcoin": ["Sectigo_Public_Server_Authentication_Root_R46"],
         "Youtube": ["GTS_Root_R1", "GTS_Root_R4"],
         "Twitch": ["Amazon_Root_CA_1"]}
anchors = []
for provider, names in roots.items():
    pem = "".join((root / "certs" / (name + ".pem")).read_text() for name in names)
    anchors.append('constexpr char ' + provider + 'CA[] = R"PEM(' + pem + ')PEM";\n')
write_if_changed(out / "counter_ca.h", "".join(anchors))

# Spotify hosts use distinct trust chains. Keep the token and CDN requests isolated.
anchors = []
for host, name in [("Account", "Starfield_Root_Certificate_Authority_-_G2"),
                   ("Player", "DigiCert_Global_Root_G2"), ("Image", "DigiCert_TLS_ECC_P384_Root_G5")]:
    pem = (root / "certs" / (name + ".pem")).read_text()
    anchors.append('constexpr char ' + host + 'CA[] = R"PEM(' + pem + ')PEM";\n')
write_if_changed(out / "spotify_ca.h", "".join(anchors))
