"""Both device profiles must have complete, independently readable sprite sets."""
from pathlib import Path
import sys
from PIL import Image

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from assets import frames, specs
from color_assets import rgb565
from mono_art import sprites

im = Image.new('RGBA', (32, 16), (255, 255, 255, 255))
for x in range(16):
    for y in range(16):
        im.putpixel((x, y), (0, 0, 0, 0))
a, b = frames(im)
assert a.getbbox() is None and b.getbbox() == (0, 0, 16, 16)
for dim in [(15, 16), (16, 17)]:
    try:
        frames(Image.new('RGBA', dim))
    except ValueError:
        pass
    else:
        raise AssertionError('accepted truncated frame')

for label, count in [('missing_sprite', 1), ('hero', 5), ('water', 9)]:
    try:
        list(sprites(label, count))
    except ValueError:
        pass
    else:
        raise AssertionError(f'accepted incomplete Mono art for {label}')

colors = set()
total = 0
mono = {}
for name, path, cols, rows in specs():
    assert name not in mono
    with Image.open(path) as im:
        cells = frames(im.convert('RGBA'), cols, rows)
    total += len(cells)
    mono[name] = list(sprites(name, len(cells)))
    assert len(mono[name]) == (4 if name == 'grass' else len(cells)), name
    for frame in mono[name]:
        assert len(frame) == 64 and set(frame) <= {0, 7, 15}, name
        assert 0 in frame and (7 in frame or name == 'grass'), name
    for cell in cells:
        colors.update(rgb565(p) for p in (cell.get_flattened_data() if hasattr(cell, "get_flattened_data") else cell.getdata()) if p[3] >= 128)
assert len(colors) <= 239

# Compare silhouettes after actual cutout compositing, including light backgrounds.
for label in ('hero', 'water', 'lava', 'grass'):
    assert len(set(map(tuple, mono[label]))) == len(mono[label]), label
for label in ('grass', 'water', 'sand', 'rock', 'tree', 'cloud', 'lava', 'obsidianwall'):
    for ground in mono[label]:
        for pose in mono['hero']:
            assert 15 in pose
            changed = sum(p != 15 and p != bg for p, bg in zip(pose, ground))
            assert changed >= 12, (label, changed)
for group in [('stairsup', 'stairsdown', 'hole'), ('ironore', 'goldore', 'gemore', 'lapis'),
              ('tree', 'sapling', 'flower', 'cactus'), ('hero', 'pig', 'cow', 'sheep', 'zombie'),
              *[[crop + str(i) for i in range(6)] for crop in ('potato', 'wheat')]]:
    assert len({tuple(mono[name][0]) for name in group}) == len(group), group
print(f'PASS: {len(mono)} sprites, {sum(map(len, mono.values()))} Mono frames, '
      f'{total} Color frames, {len(colors)} RGB565 colors')
