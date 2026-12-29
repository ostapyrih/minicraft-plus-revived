"""Plan endgame loadout inputs from spawn, replay through real Mono and Color controller paths."""
from pathlib import Path
import tempfile,subprocess,sys
from native_build import source_args
H=Path(__file__).parent
sim=Path(sys.argv[1]).resolve()
dungeon=sys.argv[2:]==['--dungeon']
def batch(d,profile,keys):
    pad=d/'pad';rows=[]
    for i,k in enumerate(['LEFT','A',*keys],1):rows.extend((f'{3*i} {k}',f'{3*i+1} -'))
    pad.write_text('\n'.join(rows)+'\n')
    subprocess.run([sim,'--display',profile,'--frames',str(len(rows)*3//2+6),'--saves',d,'--input',pad],check=True)
with tempfile.TemporaryDirectory() as work:
    t=Path(work);exe=t/'route'
    subprocess.run(['c++','-std=c++17','-O2',*source_args(),H/'wizard_route.cpp','-o',exe],check=True)
    for profile in ('mono','color'):
        d=t/profile;d.mkdir();path=d/(b'map_a'.hex()+'.named')
        keys=subprocess.check_output([exe,'dungeon' if dungeon else 'plan',path],text=True).splitlines()
        cut=len(keys)//2;batch(d,profile,keys[:cut]);before=path.read_bytes()
        batch(d,profile,[]);assert before==path.read_bytes()
        batch(d,profile,keys[cut:]);subprocess.run([exe,'verifyDungeon' if dungeon else 'verify',path],check=True)
        before=path.read_bytes();batch(d,profile,[]);assert before==path.read_bytes()
        print(f'PASS {profile}: full-health Air Wizard, mid-fight quit/reopen, first victory/reward persisted; only starting gear seeded.')
