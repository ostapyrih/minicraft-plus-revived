"""Replay ordinary inputs from a new slot to iron, optionally through both bosses."""
from pathlib import Path
import argparse,tempfile,subprocess,os
from seeded_world_studio import creation
from native_build import source_args
H=Path(__file__).parent
def seed64(txt):
    n=int(txt,0)
    if not 0<=n<=0xffffffffffffffff:raise argparse.ArgumentTypeError('expected an unsigned 64-bit seed')
    return n
parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument('--lamp',action='store_true');parser.add_argument('simulator',type=Path);parser.add_argument('--bosses',action='store_true')
mode=parser.add_mutually_exclusive_group()
mode.add_argument('--seeded',action='store_true',help='create generator 2 with default seed 256')
mode.add_argument('--seed',type=seed64,action='append',help='create a generator 2 world via its seed editor; repeat for more independent worlds')
opts=parser.parse_args();sim=opts.simulator.resolve();full=opts.bosses;lamp=opts.lamp
seeds=opts.seed or ([256] if opts.seeded else [None])
if len(set(seeds))!=len(seeds):parser.error('duplicate seed')

def batch(d,profile,keys,seed):
    pad=d/'pad';rows=[]
    fresh=not (d/(b'map_a'.hex()+'.named')).exists()
    entry=creation(seed) if fresh and seed is not None else ['LEFT','A']
    for i,k in enumerate([*entry,*keys],1):rows.extend((f'{3*i} {k}',f'{3*i+1} -'))
    pad.write_text('\n'.join(rows)+'\n')
    subprocess.run([sim,'--display',profile,'--frames',str(len(rows)*3//2+6),'--saves',d,'--input',pad],check=True)
def world(exe,t,seed):
    t.mkdir()
    plan_env=os.environ.copy()
    plan_env.pop('ARCTEST_NEW_WORLD',None)
    if seed is not None:plan_env['ARCTEST_NEW_WORLD']=str(seed)
    expected=t/'ending.expected'
    keys=subprocess.check_output([exe,'expectedEnd' if full else 'expectedLamp' if lamp else 'expected',expected],text=True,env=plan_env).splitlines()
    # Plan once. Independently create, play and reopen a fresh slot on each controller profile.
    cut=next(i+1 for i in range(len(keys)) if keys[i:i+2]==['B','B'])
    keys[cut:cut]=['#bench']
    for profile in ('mono','color'):
        d=t/profile;d.mkdir();path=d/(b'map_a'.hex()+'.named')
        assert not path.exists()
        presses=0;sequence=[]
        for key in [*keys,'#finish']:
            if not key.startswith('#'):
                sequence.append(key);presses+=1;continue
            batch(d,profile,sequence,seed);sequence=[]
            if key in ('#wizard','#knight'):
                subprocess.run([exe,key,path],check=True)
            before=path.read_bytes();batch(d,profile,[],seed);assert before==path.read_bytes()
        actual,planned=path.read_bytes(),expected.read_bytes()
        n=2+int.from_bytes(planned[:2],'little')
        assert actual[3]==(2 if seed is not None else 1), 'generator changed on restore'
        assert actual[:n]==planned[:n], 'serialized simulation differs from plan'
        assert actual[n:]==planned[n:], 'stale unused bytes in fixed SDK save slot'
        subprocess.run([exe,'verifyEnd' if full else 'verifyLamp' if lamp else 'verify',path],check=True)
        end=' -> natural gems -> Air Wizard -> Obsidian Knight + earned permanent 15 HP ceiling' if full else ''
        print(f'PASS {profile}, generator {actual[3]} seed {seed if seed is not None else 256}: empty slot -> natural ore -> 10 smelts and iron pick{end}; {presses} controller presses, no fixtures. Whole save matches.',flush=True)

with tempfile.TemporaryDirectory() as work:
    t=Path(work);exe=t/'route'
    subprocess.run(['c++','-std=c++17','-O2',*source_args(),H/'survival_route.cpp','-o',exe],check=True)
    for index,seed in enumerate(seeds):world(exe,t/str(index),seed)
    print(f'PASS {len(seeds)} independent world(s), each replayed on Mono and Color.',flush=True)
