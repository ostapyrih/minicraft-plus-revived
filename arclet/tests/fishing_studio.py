"""Start with a bench, oven, water and materials. Craft the rod, fish, cook and eat through SDK controls."""
from pathlib import Path
import tempfile,subprocess,sys
from native_build import source_args
H=Path(__file__).parent;sim=Path(sys.argv[1]).resolve()
def scroll(i,n):return ['DOWN']*i if i<=n//2 else ['UP']*(n-i)
def run(d,mode,keys):
    keys=['LEFT','A',*keys]; pad=d/'in'
    pad.write_text(''.join(f'{3*i} {k}\n{3*i+1} -\n' for i,k in enumerate(keys,1)))
    subprocess.run([sim,'--display',mode,'--input',pad,'--saves',d,'--frames',str(len(keys)*3+6)],check=True)
with tempfile.TemporaryDirectory() as work:
    t=Path(work);exe=t/'route';records=[]
    subprocess.run(['c++','-std=c++17','-O2',*source_args(),H/'fishing_route.cpp','-o',exe],check=True)
    for mode in ('mono','color'):
        d=t/mode;d.mkdir();f=d/(b'map_a'.hex()+'.named')
        plan=subprocess.check_output([exe,'seed',f],text=True).splitlines()
        rod,fish,rodid,fishid,nr,ni=map(int,plan[0].split()[1:]);expected=' '.join(plan[-1].split()[1:])
        craft=lambda i:['B',*scroll(i,nr),'A','B']
        bag=lambda i:['B','RIGHT',*scroll(i,ni),'A','B']
        assert plan[1]=='CAST';run(d,mode,[*craft(rod),*bag(rodid)]);subprocess.run([exe,'cast',f],check=True)
        old=f.read_bytes();run(d,mode,[]);assert old==f.read_bytes()
        keys=[]
        for action in plan[2:-1]:keys+=['A'] if action=='WAIT' else bag(rodid)
        run(d,mode,[*keys,*craft(fish),*bag(fishid)])
        assert subprocess.check_output([exe,'meal',f],text=True).strip()==expected
        old=f.read_bytes();run(d,mode,[]);assert old==f.read_bytes();records.append(old)
        print(f'PASS {mode}: crafted a rod from wood/string, cast on shore, cold reopen with line out, caught a fish, cooked at oven, ate it; hunger, uses and turn {expected}.')
    assert records[0]==records[1]
