"""Differential movement traces. A mismatch must produce a failing exit status."""
from pathlib import Path
import subprocess
import re
import sys
import tempfile

from native_build import source_args
from acceptance import verify_source

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent / 'tools'))
from rules import J
from mechanics import method

FIELDS = ('moved', 'x_px', 'y_px', 'facing_x', 'facing_y', 'walk_counter', 'pose_changed')


def oracle(tmp):
    source = (HERE / 'MovementOracle.java.in').read_text()
    for marker, file, signatures in [
        ('LEVEL', 'level/Level.java', ['public static int calculateMaxFrontClosestTile(']),
        ('ENTITY', 'entity/Entity.java', ['public boolean move(int xd, int yd)',
            'protected boolean moveX(', 'protected boolean moveY(',
            'protected boolean moveByEntityHitBoxChecks(']),
        ('MOB', 'entity/mob/Mob.java', ['public boolean move(int xd, int yd)',
            'private boolean move(int xd, int yd, boolean changeDir)']),
    ]:
        source = source.replace('// ' + marker, '\n'.join(method(file, sig) for sig in signatures))
    # Extract the real walking frame choice. Never reimplement it in the test.
    player = (J / 'entity/mob/Player.java').read_text()
    phase, = re.findall(r'curSprite = spriteSet\[dir.getDir\(\)\]\[(.*?)\];', player)
    source = source.replace('/* PHASE */', phase)
    java = tmp / 'MovementOracle.java'
    java.write_text(source)
    subprocess.run(['java', '-m', 'jdk.compiler/com.sun.tools.javac.Main', '-d', tmp,
                    J / 'entity/Direction.java', java], check=True)
    return ['java', '-cp', tmp, 'MovementOracle']


def native_pose(tmp):
    source = (HERE.parent / 'src/native_render.cpp').read_text()
    lines, = re.findall(r'(unsigned fr = [^;]+;\s+unsigned flip = [^;]+;)\s+playerSprite\(skin,fr,cx\*cell,cy\*cell,flip\);', source)
    # Only the change of (frame, flip) matters, independent of SDK flag value.
    (tmp / 'movement_pose.h').write_text("""
unsigned pose(const play::State &s) {
    constexpr unsigned ARC_FLIP_X = 1;
    """ + lines + """
    return (fr << 1) | !!flip;
}
""")


def cases():
    for name, dx, dy in [('right', 1, 0), ('left', -1, 0), ('up', 0, -1), ('down', 0, 1)]:
        yield name, (0, 0), [(dx, dy)] * 16
        yield name + '-wall', (dx, dy), [(dx, dy)] * 8 + [(-dx, -dy)] * 8
    yield 'turn', (0, 0), [(1, 0), (0, -1), (-1, 0), (0, 1)] * 4


def run():
    data, labels = [], []
    for name, wall, commands in cases():
        data.extend((*wall, len(commands)))
        for tick, (dx, dy) in enumerate(commands, 1):
            data.extend((dx, dy))
            labels.append((name, tick))
    payload = ' '.join(map(str, data)) + '\n'

    def trace(cmd):
        lines = subprocess.check_output(cmd, text=True, input=payload).splitlines()
        rows = [tuple(map(int, line.split())) for line in lines]
        if len(rows) != len(labels) or not rows or any(len(r) != len(FIELDS) for r in rows):
            raise ValueError(f'Incomplete movement trace from {cmd[0]}')
        # Compare animation transitions within one facing direction. Absolute
        # sprite IDs and mirroring flags belong to different render backends.
        normalized = []
        for (_, tick), row in zip(labels, rows):
            changed = tick > 1 and previous[3:5] == row[3:5] and row[-1] != previous[-1]
            normalized.append((*row[:-1], int(changed)))
            previous = row
        return normalized

    with tempfile.TemporaryDirectory() as work:
        tmp = Path(work)
        expected = trace(oracle(tmp))
        native_pose(tmp)
        exe = tmp / 'movement'
        subprocess.run(['c++', '-std=c++17', '-O2', '-I', tmp, *source_args(), HERE / 'movement_driver.cpp',
                        '-o', exe], check=True)
        actual = trace([exe])
    failed = 0
    totals = dict.fromkeys(FIELDS, 0)
    seen = set()
    for (name, tick), java, native in zip(labels, expected, actual):
        if java == native:
            continue
        failed += 1
        for key, a, b in zip(FIELDS, java, native):
            totals[key] += int(a != b)
        if name not in seen:
            seen.add(name)
            diff = ', '.join(f'{key} Java={a} Arclet={b}' for key, a, b in zip(FIELDS, java, native) if a != b)
            print(f'{name} input {tick}: {diff}')
    print('Mismatches by field:', totals)
    print(f'Movement: {failed}/{len(labels)} input results differ', flush=True)
    return failed


if __name__ == '__main__':
    verify_source(J)
    sys.exit(int(bool(run())))
