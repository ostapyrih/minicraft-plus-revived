"""Actual controller farming on both displays; fixture supplies station/wood/water, no finished food or seeds."""
from pathlib import Path
import tempfile,subprocess,sys
from native_build import source_args
H=Path(__file__).parent
sim=Path(sys.argv[1]).resolve()
def batch(d,profile,keys):
    pad=d/'pad';rows=[]
    for i,k in enumerate(['LEFT','A',*keys],1):rows.extend((f'{3*i} {k}',f'{3*i+1} -'))
    pad.write_text('\n'.join(rows)+'\n')
    subprocess.run([sim,'--display',profile,'--frames',str(len(rows)*3//2+6),'--saves',d,'--input',pad],check=True)
with tempfile.TemporaryDirectory() as work:
    t=Path(work);exe=t/'route'
    subprocess.run(['c++','-std=c++17','-O2',*source_args(),H/'farm_route.cpp','-o',exe],check=True)
    for profile in ('mono','color'):
        d=t/profile;d.mkdir();path=d/(b'map_a'.hex()+'.named')
        keys=subprocess.check_output([exe,'plan',path],text=True).splitlines()
        # Split during a sustained growth (UP) sequence, never mid-menu.
        mid=next(i for i in range(len(keys)//3,len(keys)-5) if keys[i:i+5]==['UP']*5)
        batch(d,profile,keys[:mid]);before=path.read_bytes();batch(d,profile,[]);assert path.read_bytes()==before
        batch(d,profile,keys[mid:]);subprocess.run([exe,'verify',path],check=True)
        print(f'PASS {profile}: craft wood hoe, till -> seed -> mature -> harvest/replant -> oven -> eat bread; restart mid-growth.')
