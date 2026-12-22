"""Fresh seed to iron pick, no fixture slot."""
from pathlib import Path
import tempfile,subprocess,sys
from native_build import source_args
H=Path(__file__).parent
sim=Path(sys.argv[1]).resolve()

def batch(d,profile,keys):
    pad=d/'pad';rows=[]
    for i,k in enumerate(['A','A',*keys],1):rows.extend((f'{3*i} {k}',f'{3*i+1} -'))
    pad.write_text('\n'.join(rows)+'\n')
    subprocess.run([sim,'--display',profile,'--frames',str(len(rows)*3//2+6),'--saves',d,'--input',pad],check=True)
with tempfile.TemporaryDirectory() as work:
    t=Path(work);exe=t/'route'
    subprocess.run(['c++','-std=c++17','-O2',*source_args(),H/'survival_route.cpp','-o',exe],check=True)
    for profile in ('mono','color'):
        d=t/profile;d.mkdir();path=d/(b'map_a'.hex()+'.named')
        expected=t/(profile+'.expected')
        keys=subprocess.check_output([exe,'expected',expected],text=True).splitlines()
        assert not path.exists()
        # First use of the bag (after building the first station) is a stable non-menu checkpoint.
        cut=next(i+1 for i in range(len(keys)) if keys[i:i+2]==['B','B'])
        # Stop just after a completed UI sequence. Both batches start from the game entry point.
        batch(d,profile,keys[:cut]);before=path.read_bytes()
        batch(d,profile,[]);assert before==path.read_bytes()
        batch(d,profile,keys[cut:]);assert path.read_bytes()==expected.read_bytes(), 'entire saved simulation differs from plan';subprocess.run([exe,'verify',path],check=True)
        print(f'PASS {profile}: fresh slot -> harvest -> workbench -> cave -> furnace/10 iron -> anvil and iron pick; {len(keys)} controller presses, no fixtures.')
