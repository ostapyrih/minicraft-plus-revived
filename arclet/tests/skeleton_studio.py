"""A disclosed in-game encounter, saved before the impact on both real Studio displays."""
from pathlib import Path
import tempfile,subprocess,sys
from native_build import source_args
H=Path(__file__).parent;sim=Path(sys.argv[1]).resolve()
def run(sim,d,profile,keys):
    keys=['LEFT','A',*keys]; pad=d/'input'
    pad.write_text(''.join(f'{3*i} {k}\n{3*i+1} -\n' for i,k in enumerate(keys,1)))
    subprocess.run([sim,'--display',profile,'--input',pad,'--saves',d,'--frames',str(len(keys)*3+6)],check=True)
with tempfile.TemporaryDirectory() as work:
    t=Path(work);exe=t/'route'
    subprocess.run(['c++','-std=c++17','-O2',*source_args(),H/'skeleton_route.cpp','-o',exe],check=True)
    records=[]
    for profile in ('mono','color'):
        d=t/profile;d.mkdir();f=d/(b'map_a'.hex()+'.named')
        subprocess.run([exe,'seed',f],check=True);run(sim,d,profile,['UP'])
        subprocess.run([exe,'flight',f],check=True);before=f.read_bytes();run(sim,d,profile,[]);assert f.read_bytes()==before
        run(sim,d,profile,['UP']*4);subprocess.run([exe,'hit',f],check=True);records.append(f.read_bytes())
        print(f'PASS {profile}: a live skeleton acquired the player, fired, its arrow persisted across reopen and damaged the player; blocked UP is a real controller turn.')
    assert records[0]==records[1]
