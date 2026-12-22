from native_build import source_args
"""Verify the actual on-screen furnace recipe through six-button controls from an explicit mid-game fixture."""
from pathlib import Path
import tempfile,subprocess,sys
here=Path(__file__).parent;sim=Path(sys.argv[1]).resolve()
with tempfile.TemporaryDirectory() as tmp:
    t=Path(tmp);exe=t/'fixture'
    subprocess.run(['c++','-std=c++17',*source_args(),str(here/'metal_fixture.cpp'),'-o',exe],check=True)
    for profile in ('mono','color'):
        saves=t/profile;saves.mkdir();path=saves/(b'map_a'.hex()+'.named')
        idx=int(subprocess.check_output([exe,'seed',path]));rows=['2 A','3 -','5 A','6 -','9 B','10 -']
        for i in range(idx):rows += [f'{12+2*i} DOWN',f'{13+2*i} -']
        end=12+2*idx;rows.extend([f'{end} A',f'{end+1} -',f'{end+3} B',f'{end+4} -'])
        controls=saves/'input';controls.write_text('\n'.join(rows)+'\n')
        subprocess.run([sim,'--display',profile,'--frames',str(end+26),'--saves',saves,'--input',controls],check=True)
        subprocess.run([exe,'verify',path],check=True)
        print(f'PASS {profile}: selected Local 1, opened crafting, selected iron by controller. Exactly 3 iron ore + 1 coal consumed, 1 ingot persisted.')

