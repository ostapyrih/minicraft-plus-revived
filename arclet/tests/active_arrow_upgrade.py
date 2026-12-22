"""Use an actual v16 simulator + its matching scenario fixture; no guessed old bytes.
python arclet/tests/active_arrow_upgrade.py OLD_SIM OLD_SKELETON_ROUTE NEW_SIM
"""
import sys,tempfile,subprocess
from pathlib import Path
from native_build import source_args
old,oldroute,new=(Path(p).resolve() for p in sys.argv[1:]);H=Path(__file__).parent
def step(sim,folder,mode,moves):
    pad=folder/'input';keys=['A','A',*moves];pad.write_text(''.join(f'{3*i} {k}\n{3*i+1} -\n' for i,k in enumerate(keys,1)))
    subprocess.run([sim,'--display',mode,'--input',pad,'--saves',folder,'--frames',str(len(keys)*3+6)],check=True)
with tempfile.TemporaryDirectory() as work:
    p=Path(work);verifier=p/'current'
    subprocess.run(['c++','-std=c++17','-O2',*source_args(),H/'skeleton_route.cpp','-o',verifier],check=True)
    for mode in ('mono','color'):
        d=p/mode;d.mkdir();f=d/(b'map_a'.hex()+'.named')
        subprocess.run([oldroute,'seed',f],check=True);step(old,d,mode,['UP']);subprocess.run([oldroute,'flight',f],check=True)
        previous=f.read_bytes();assert previous[2]==16;step(new,d,mode,[]);assert f.read_bytes()==previous
        step(new,d,mode,['UP']*4);assert f.read_bytes()[2]>=17;subprocess.run([verifier,'hit',f],check=True)
        print(f'PASS {mode}: actual v16 skeleton arrow remained in flight on open, landed after migration; player damage (once), source mob and cooldown survived.')
