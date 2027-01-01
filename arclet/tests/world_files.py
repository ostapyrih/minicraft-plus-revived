"""Run with SDK directory and Studio simulator path. Uses temporary profile saves."""
import argparse
import struct
import subprocess
import sys
import tempfile
from pathlib import Path
from native_build import source_args, SRC

parser=argparse.ArgumentParser()
parser.add_argument('sdk',type=Path)
parser.add_argument('simulator',type=Path)
parser.add_argument('--nearby',action='store_true')
args=parser.parse_args()
sdk,sim=args.sdk.resolve(),args.simulator.resolve()
with tempfile.TemporaryDirectory() as work:
    root = Path(work)
    exe = root / 'world'
    original = root / 'large'
    subprocess.run(['c++', '-std=c++17', '-O1', '-I', sdk/'sdk/include', '-I', sdk/'engine/include',
                    *source_args(), SRC/'native_saves.cpp', SRC.parent/'tests/world_file_test.cpp',
                    '-o', exe], check=True)
    subprocess.run([exe, original], check=True)
    for moving in (False, True):
        inputs = root / 'pad'
        inputs.write_text('1 -\n2 LEFT\n3 -\n5 A\n6 -\n' + ('11 LEFT\n48 -\n' if moving else ''))
        history = []
        for display in ('mono', 'color'):
            saves = root / str(moving) / display
            saves.mkdir(parents=True)
            file = saves / (b'map_a'.hex()+'.named')
            file.write_bytes(original.read_bytes())
            for attempt in (1, 2):
                out = saves / str(attempt)
                out.mkdir()
                subprocess.run([sim, '--display', display, '--buttons', 'core', '--frames', '90',
                                '--input', inputs, '--saves', saves, '--snap', '8,30,89', '--out', out], check=True)
                data = file.read_bytes()
                start = 7 if data[2] == 33 else 2
                assert data[start] == 29, data[:16]
                pos = 2 + int.from_bytes(data[:2], "little")
                cells = set()
                while pos < len(data)-4:
                    assert data[pos] >= 8
                    if data[pos+5]!=255:
                        cells.add(data[pos+1:pos+6])
                    pos += data[pos]
                assert pos == len(data)-4 and len(cells) == 2580, (len(cells),len(data))
                # 84 live frames after selecting the profile, at 20 FPS.
                assert struct.unpack_from('<I', data, start+10)[0] == 252 * attempt
                if display == 'mono':
                    history.append(data)
                else:
                    assert data == history[attempt-1]
        print('PASS identical Mono and Color after two cold opens, moving =', moving)
    if args.nearby:
        subprocess.run([sys.executable, SRC.parent/'tests/nearby_studio.py', sim, '--paged', original],check=True)
