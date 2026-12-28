"""Verify self-test output against the embedded files from the same web build."""
import json
from pathlib import Path
import re
import sys
import zlib

root = Path(__file__).resolve().parents[1]
log = Path(sys.argv[1]).read_text()
assert '[TEST] END' in log
assert '[TEST] /api/status HTTP/1.1 401' in log
assert '[TEST] /api/settings HTTP/1.1 400' in log
assert '[TEST] /api/media HTTP/1.1 422' in log
assert log.count('[HTTP] rejected') == 2
assert log.count('[HTTP] committed') == 3
assert '[TEST] TFT readback f800 07e0 001f' in log
statuses = [json.loads(row) for row in re.findall(r'\[TEST\] (\{.*\})', log)]
assert statuses and all(s['lang'] in ('en', 'de') and 'apPassword' not in s for s in statuses)
assert [s['kind'] for s in statuses[1:4]] == [1, 2, 2]
assert statuses[2]['crc'] == statuses[3]['crc']
assert statuses[4]['paused'] and statuses[4]['speed'] == 125
assert statuses[-1]['frames'] == 16 and not statuses[-1]['fault']
assets = (root / '.pio/build/cyd/generated/assets.h').read_text()
paths = dict(Page='/', App='/app.js', I18n='/i18n.js', Codec='/codec.js', Css='/style.css', Font='/sans.woff',
             HomeAssistant='/cyd.yaml', Actors='/actors.js', Faces='/faces.js', License='/FONT-LICENSE.txt')
for name, path in paths.items():
    text = re.search(r'char ' + name + r'\[\] = \{([^}]+)\}', assets)[1]
    buf = bytes(map(int, text.strip().rstrip(',').split(',')))
    assert f'GET {path} {len(buf)} bytes crc={zlib.crc32(buf):08x} OK' in log
assert re.search(r'GET /api/media \d+ bytes crc=[0-9a-f]{8} OK', log)
tiles = (root / '.pio/build/cyd/generated/atlas.bin').read_bytes()
assert f'GET /atlas.bin {len(tiles)} bytes crc={zlib.crc32(tiles):08x} OK' in log
times = list(map(int, re.findall(r'frame=1 of 16 ms=(\d+)', log)))
assert len(times) >= 5
periods = [b-a for a, b in zip(times[-5:-1], times[-4:])]
assert all(1300 < n < 1450 for n in periods)
print('HTTP, upload, rejected files, display, settings, assets OK. Last periods (ms)', periods)
