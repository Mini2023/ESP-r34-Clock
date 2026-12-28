"""USB helper tests, independent of the installed graphics hardware."""
from pathlib import Path
import runpy
import subprocess
from unittest.mock import patch

helper = runpy.run_path(str(Path(__file__).parents[1] / 'tools' / 'usb-stats.py'))
packet, reader = helper['packet'], helper['gpu_reader']
assert packet(7.7, 45, 99.8) == b'CYD 8 45 100\n'
assert packet(-4, 102, 0) == b'CYD 0 100 0\n'
assert packet(11, 42, None) == b'CYD 11 42\n'

with patch('shutil.which', return_value='nvidia-smi'), patch.object(Path, 'glob', return_value=[]):
    get = reader()
    with patch('subprocess.check_output', side_effect=[
            b'0\n', b'38\n', b'100\n', b'N/A', b'101', subprocess.TimeoutExpired('gpu', 1)]):
        assert [get() for _ in range(6)] == [0, 38, 100, None, None, None]

with patch('shutil.which', return_value=None), patch.object(Path, 'glob', return_value=[Path('gpu')]):
    get = reader()
    with patch.object(Path, 'read_text', side_effect=['61\n', 'invalid', OSError()]):
        assert [get() for _ in range(3)] == [61, None, None]

print('PASS USB packets, NVIDIA and DRM sensors, absent readings and timeout')
