"""One real controller workflow on each profile: sand, furnace glass and water-bucket obsidian."""
from pathlib import Path
import tempfile,subprocess,sys
from native_build import source_args
H=Path(__file__).parent;sim=Path(sys.argv[1]).resolve()
def scroll(i,n):return ['DOWN']*i if i<=n//2 else ['UP']*(n-i)
def run(d,mode,keys):
    keys=['LEFT','A',*keys]; pad=d/'in';pad.write_text(''.join(f'{3*i} {k}\n{3*i+1} -\n' for i,k in enumerate(keys,1)))
    subprocess.run([sim,'--display',mode,'--input',pad,'--saves',d,'--frames',str(len(keys)*3+6)],check=True)
with tempfile.TemporaryDirectory() as work:
    t=Path(work);exe=t/'route';records=[]
    subprocess.run(['c++','-std=c++17','-O2',*source_args(),H/'landscape_route.cpp','-o',exe],check=True)
    for mode in ('mono','color'):
        d=t/mode;d.mkdir();f=d/(b'map_a'.hex()+'.named')
        bucket,glass,shovel,empty,full,nr,ni=map(int,subprocess.check_output([exe,'seed',f],text=True).split())
        craft=lambda i:['B',*scroll(i,nr),'A','B'];bag=lambda i:['B','RIGHT',*scroll(i,ni),'A','B']
        run(d,mode,[*bag(shovel),*craft(bucket),'RIGHT',*bag(empty)]);subprocess.run([exe,'water',f],check=True)
        old=f.read_bytes();run(d,mode,[]);assert old==f.read_bytes()
        run(d,mode,['UP',*bag(full),'DOWN',*craft(glass)]);subprocess.run([exe,'glass',f],check=True);records.append(f.read_bytes())
        print(f'PASS {mode}: crafted iron bucket, dug fourth unit of sand, scooped water, cold reopen, water on lava produced obsidian, furnace spent four sand + coal for glass.')
    assert records[0]==records[1]
