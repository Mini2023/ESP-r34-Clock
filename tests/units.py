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
    out = project / "build/generated"
    assert not (out / "access.h").exists()
    assert "I18n[]" in (out / "assets.h").read_text()
    return (out / "unit.h").read_text()

with tempfile.TemporaryDirectory() as tmp:
    project = Path(tmp)
    for folder in ("tools", "web", "certs"):
        (project / folder).symlink_to(root / folder, target_is_directory=True)
    public = build(project, "")
    assert 'InitialKey[] = ""' in public
    assert build(project, "A-01") == public
    private = project / ".secrets"
    assert not private.exists()
    private.mkdir()
    (private / "ap-password.txt").write_text("ignored-password")
    (private / "unit-A-01.txt").write_text("private-device")
    assert "private-device" in build(project, "A-01")
    assert build(project, "A-02") == build(project, "") == public
    (private / "unit-A-01.txt").write_text("bad")
    try:
        build(project, "A-01")
    except ValueError as e:
        assert "password" in str(e)
    else:
        raise AssertionError("Invalid unit password accepted")
    for bad in ["../bad", "internal/01", "x"*33, " "]:
        try:
            build(project, bad)
        except ValueError as e:
            assert "CYD_UNIT" in str(e)
        else:
            raise AssertionError("Invalid unit name accepted")
print("PASS public build without secrets, optional private credentials and unit isolation")
