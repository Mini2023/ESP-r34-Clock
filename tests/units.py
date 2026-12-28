"""Run the real PlatformIO hook in a disposable tree, without device secrets."""
from pathlib import Path
import os
import runpy
import tempfile
from unittest.mock import patch

root = Path(__file__).resolve().parents[1]

class Build(dict):
    def subst(self, variable):
        assert variable == "$BUILD_DIR"
        return str(Path(self["PROJECT_DIR"]) / "build")

    def Append(self, **kwargs):
        assert "CPPPATH" in kwargs

def build(project, unit):
    opts = {"CYD_UNIT": unit, "CYD_SPOTIFY_TEST": "0", "CYD_SELFTEST": "0", "CYD_FACE_TEST": "0"}
    with patch.dict(os.environ, opts):
        runpy.run_path(str(root / "tools/embed.py"), init_globals={
            "Import": lambda name: None, "env": Build(PROJECT_DIR=str(project))
        })
    key = project / ".secrets" / (f"unit-{unit}.txt" if unit else "ap-password.txt")
    assert key.stat().st_mode & 0o077 == 0
    secret = key.read_text().strip()
    out = project / "build/generated"
    assert len(secret) == 14 and secret in (out / "access.h").read_text()
    assert secret.encode() not in (out / "atlas.bin").read_bytes()
    return secret

with tempfile.TemporaryDirectory() as tmp:
    project = Path(tmp)
    for folder in ("tools", "web", "certs"):
        (project / folder).symlink_to(root / folder, target_is_directory=True)
    old = build(project, "")
    key = build(project, "A-01")
    other = build(project, "A-02")
    assert len({key, other, old}) == 3
    assert key == build(project, "A-01")
    assert old == build(project, "")
    for bad in ["../bad", "internal/01", "x"*33, " "]:
        try:
            build(project, bad)
        except ValueError as e:
            assert "CYD_UNIT" in str(e)
        else:
            raise AssertionError("Invalid unit name accepted")
print("PASS isolated per-unit credentials and existing build compatibility")
