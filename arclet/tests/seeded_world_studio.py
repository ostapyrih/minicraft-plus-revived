"""A clean controller route on both profiles, no player position/item fixtures. Run with the Studio simulator path."""
from pathlib import Path
import sys, subprocess, tempfile
from native_build import source_args
HERE=Path(__file__).resolve().parent
SEED=0x8000000100000100
SLOT=b'map_a'.hex()+'.named'

def creation(seed):
    # The left-most digit is highest. The editor starts on digit 15 at the low nibble of slot A's 0x100.
    old=f'{0x100:016x}';new=f'{seed:016x}';idx=15;keys=['LEFT','LEFT']
    for pos in range(15,-1,-1):
        diff=(int(new[pos],16)-int(old[pos],16))%16
        if not diff:continue
        k=(idx-pos)%16
        keys+=(['LEFT']*k if k<=8 else ['RIGHT']*(16-k))
        keys+=(['UP']*diff if diff<=8 else ['DOWN']*(16-diff))
        idx=pos
    return keys+['A']

def pad(path,steps):
    path.write_text(''.join(f'{f} {k}\n{f+1} -\n' for f,k in sorted(steps)))
def solo(sim,d,mode,keys,output=None):
    f=d/'single.pad';pad(f,[(3*i,k) for i,k in enumerate(keys,1)])
    end=3*len(keys)+8
    cmd=[sim,'--input',f,'--saves',d,'--display',mode,'--frames',str(end)]
    if output is not None:
        output.mkdir(exist_ok=True);cmd+=['--snap',str(end-2),'--out',output]
    subprocess.run(cmd,check=True,stdout=subprocess.DEVNULL)
    if output is not None:return output/f'frame_{end-2:05d}.png'
def compile_probe(t):
    exe=t/'route'
    subprocess.run(['c++','-std=c++17','-O2',*source_args(),HERE/'seeded_world_route.cpp','-o',exe],check=True)
    return exe

def run(sim,t):
    probe=compile_probe(t);rows=subprocess.check_output([probe,'plan'],text=True).splitlines()
    legs=[];keys=[]
    for r in rows:
        if r.startswith('@ '):legs.append((keys,r.split()[1:]));keys=[]
        else:keys.append(r)
    assert not keys and len(legs)==2;captures=[]
    for mode in ('mono','color'):
        d=t/mode;d.mkdir();f=d/SLOT;caps=[]
        solo(sim,d,mode,creation(SEED));subprocess.run([probe,'check',f,f'{SEED:x}'],check=True)
        for walk,expected in legs:
            solo(sim,d,mode,['LEFT','A',*walk])
            subprocess.run([probe,'check',f,f'{SEED:x}',*expected],check=True)
            saved=f.read_bytes();caps.append(saved)
            solo(sim,d,mode,['LEFT','A']);assert f.read_bytes()==saved,'cold reopen mutated seeded state'
        captures.append(caps)
    assert captures[0]==captures[1]
    print('PASS: both displays created the full-width seed in the editor, left the finite 128×128 map, cleared a natural expansion tree, cold reopened outside, walked home and cold reopened again; both full save images matched.')
if __name__=='__main__':
    with tempfile.TemporaryDirectory() as work:run(Path(sys.argv[1]).resolve(),Path(work))
