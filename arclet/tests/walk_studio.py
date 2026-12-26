"""Drive the actual Studio entry point, inspect scroll and reopen a sub-tile save."""
import subprocess
import sys
import tempfile
from pathlib import Path
from PIL import Image

sim = Path(sys.argv[1]).resolve()
for display in ('mono', 'color'):
    with tempfile.TemporaryDirectory() as work:
        root = Path(work)
        saves = root / 'saves'
        saves.mkdir()
        for attempt in range(2):
            out = root / str(attempt)
            out.mkdir()
            pad = out / 'pad'
            pad.write_text('1 -\n2 A\n3 -\n5 A\n6 -\n' +
                           ('10 DOWN\n15 -\n' if not attempt else ''))
            subprocess.run([sim, '--display', display, '--input', pad, '--frames', '24',
                            '--snap', '10,11,12,13,14,15,18', '--out', out, '--saves', saves], check=True)
            data = (saves / (b'map_a'.hex() + '.named')).read_bytes()
            assert data[2] == 28 and data[3] == 0x78, (display, data[:12])
            def image(n):
                return Image.open(out / f'frame_{n:05d}.png').convert('RGB')
            if not attempt:
                before = data
                last = image(18)
                assert len({image(i).tobytes() for i in range(10,16)}) == 6
            else:
                assert data == before
                assert image(18).tobytes() == last.tobytes()
        print(display, 'PASS: held direction, six distinct frames, exact position and frame on reopen')
