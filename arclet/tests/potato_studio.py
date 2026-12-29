"""Actual Mono and Color controller paths with one weak zombie and a hoe/oven; no potato, meal or crop injected."""
from pathlib import Path
import tempfile,subprocess,sys
from native_build import source_args
H=Path(__file__).parent;sim=Path(sys.argv[1]).resolve()
def batch(d,profile,keys):
    pad=d/'pad';keys=['LEFT','A',*keys]
    pad.write_text(''.join(f'{3*i} {k}\n{3*i+1} -\n' for i,k in enumerate(keys,1)))
    subprocess.run([sim,'--display',profile,'--frames',str(len(keys)*3+6),'--saves',d,'--input',pad],check=True)
with tempfile.TemporaryDirectory() as work:
    t=Path(work);exe=t/'route'
    subprocess.run(['c++','-std=c++17','-O2',*source_args(),H/'potato_route.cpp','-o',exe],check=True)
    records=[]
    for profile in ('mono','color'):
        d=t/profile;d.mkdir();path=d/(b'map_a'.hex()+'.named')
        keys=subprocess.check_output([exe,'plan',path],text=True).splitlines()
        mid=next(i for i in range(len(keys)//3,len(keys)-5) if keys[i:i+5]==['UP']*5)
        batch(d,profile,keys[:mid]);before=path.read_bytes();batch(d,profile,[]);assert path.read_bytes()==before
        batch(d,profile,keys[mid:]);subprocess.run([exe,'verify',path],check=True)
        records.append(path.read_bytes());print(f'PASS {profile}: zombie kill, seedless immature replant, ripe yield, oven/eat, clothes + potato persist across reopen.')
    assert records[0]==records[1]
