"""Protect both the M2 reference and the arena's ROM layout."""
from pathlib import Path
import subprocess
import sys
import tempfile

room = Path('build/room')
arena = Path('build/arena')
with tempfile.TemporaryDirectory(dir='build') as temp:
    subprocess.run([sys.executable, 'tools/trial.py', temp], check=True)
    for name in ('solid', 'tiles', 'map', 'palette', 'sprites'):
        path = name + '.hex'
        data = (arena / path).read_bytes()
        assert data == (Path(temp) / path).read_bytes(), path
        old = (room / path).read_bytes()
        if name == 'sprites':
            values = [int(p, 16) for p in data.split()]
            assert len(values) == 65536 and 0 <= min(values) <= max(values) < 16
            assert data.split()[:83*256] == old.split()[:83*256]
            for i in range(84, 256):
                assert any(values[i*256:(i+1)*256]), i
        elif name == 'palette':
            assert len(data.split()) == 256
            assert data.split()[:224] == old.split()[:224]
        else:
            assert data == old, path
print('Arena ROM layout, repeat generation and M2 prefix OK')
