"""Compile domain, authority, codecs and host-only tests as independent C++ translation units."""
from pathlib import Path
from contextlib import contextmanager
import subprocess,sys,tempfile
HERE=Path(__file__).resolve().parent
SRC=HERE.parent/'src'
TESTS=('inventory_test','walk_test','recovery_test','sapling_village_test','sapling_test','village_world_test','lantern_test','creeper_test','slime_test','game_test','progression_test','coop_test','cloud_worlds_test','food_test','chest_test','wizard_test','dungeon_test','farm_test','knight_test','landmark_test','armor_test','heart_test','terrain_test','wool_test','summon_test','daylight_test','ranged_test','sleep_test','skeleton_test','fishing_test','landscape_test','potato_test','local_roster_test','construction_test','cloud_import_test','generator_identity_test')
_objects = None


def source_args():
    units = _objects if _objects is not None else sorted([
        *SRC.glob('domain_*.cpp'), *SRC.glob('coop_*.cpp'), *SRC.glob('storage_*.cpp')])
    return ['-I', str(SRC), '-ffp-contract=off', *map(str, units)]


@contextmanager
def shared_objects():
    """Compile the real domain once per parity run. Never reuse a previous build."""
    global _objects
    with tempfile.TemporaryDirectory() as work:
        args = source_args()
        subprocess.run(['c++', '-std=c++17', '-O2', '-c', *args], cwd=work, check=True)
        objects = sorted(Path(work).glob('*.o'))
        if not objects or len(objects) != len(args[3:]):
            raise RuntimeError('Incomplete parity build')
        _objects = objects
        try:
            yield
        finally:
            _objects = None


def main(names):
    for name in names:
        if name not in TESTS:raise SystemExit('unknown native test: '+name)
        with tempfile.TemporaryDirectory() as t:
            out=Path(t)/name
            subprocess.run(['c++','-std=c++17','-O2',*source_args(),str(HERE/(name+'.cpp')),'-o',out],check=True)
            subprocess.run([out],check=True)
if __name__=='__main__':main(sys.argv[1:] or TESTS)
