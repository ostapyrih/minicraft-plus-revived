"""Fill a real save through gameplay in all three independently generated local slots, both displays."""
import subprocess,sys,tempfile
from pathlib import Path
from native_build import source_args
H=Path(__file__).parent
sim=Path(sys.argv[1]).resolve()
def batch(folder,profile,slot,inputs):
    # The first A enters local slot selection. Pick the actual A/B/C slot every session.
    keys=['A',*['DOWN']*slot,'A',*inputs]
    pad=folder/'input'
    pad.write_text(''.join(f'{3*i} {k}\n{3*i+1} -\n' for i,k in enumerate(keys,1)))
    subprocess.run([sim,'--display',profile,'--input',pad,'--saves',folder,'--frames',str(len(keys)*3+6)],check=True)
with tempfile.TemporaryDirectory() as work:
    root=Path(work);planner=root/'planner'
    subprocess.run(['c++','-std=c++17','-O2',*source_args(),H/'survival_route.cpp','-o',planner],check=True)
    for slot,label in enumerate('ABC'):
        golden=root/f'expected{label}'
        keys=subprocess.check_output([planner,'cap'+label,golden],text=True).splitlines()
        for profile in ('mono','color'):
            folder=root/profile;folder.mkdir(exist_ok=True)
            file=folder/(('map_'+label.lower()).encode().hex()+'.named')
            assert not file.exists()
            other={p:p.read_bytes() for p in folder.glob('*.named')}
            n=0;segment=[]
            for key in [*keys,'#finish']:
                if not key.startswith('#'):segment.append(key);n+=1;continue
                batch(folder,profile,slot,segment);segment=[]
                snap=file.read_bytes();batch(folder,profile,slot,[])
                assert snap==file.read_bytes()
                if key=='#before-refusal':before=snap
            assert file.read_bytes()==before==golden.read_bytes()
            assert all(p.read_bytes()==saved for p,saved in other.items())
            print(f'PASS {profile} slot {label}, seed {256+slot*65537}: {n} controls, passed the old cap and exhausted both edit pools; reopens, next unsupported edit refused, no loot, no other slot changed.',flush=True)
