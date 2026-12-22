"""Replay ordinary inputs from a new slot to iron, optionally through both bosses."""
from pathlib import Path
import tempfile,subprocess,sys
from native_build import source_args
H=Path(__file__).parent
sim=Path(sys.argv[1]).resolve()
full=sys.argv[2:]==['--bosses']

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
        keys=subprocess.check_output([exe,'expectedEnd' if full else 'expected',expected],text=True).splitlines()
        assert not path.exists()
        # Restart after initial bench craft, and inside both fights when requested.
        cut=next(i+1 for i in range(len(keys)) if keys[i:i+2]==['B','B'])
        keys[cut:cut]=['#bench']
        presses=0;sequence=[]
        for key in [*keys,'#finish']:
            if not key.startswith('#'):
                sequence.append(key);presses+=1;continue
            batch(d,profile,sequence);sequence=[]
            if key in ('#wizard','#knight'):
                subprocess.run([exe,key,path],check=True)
            before=path.read_bytes();batch(d,profile,[]);assert before==path.read_bytes()
        actual,planned=path.read_bytes(),expected.read_bytes()
        n=2+int.from_bytes(planned[:2],'little')
        assert actual[:n]==planned[:n], 'serialized simulation differs from plan'
        assert actual[n:]==planned[n:], 'stale unused bytes in fixed SDK save slot'
        subprocess.run([exe,'verifyEnd' if full else 'verify',path],check=True)
        end=' -> natural gems -> Air Wizard -> Obsidian Knight + earned permanent 15 HP ceiling' if full else ''
        print(f'PASS {profile}: empty slot -> natural ore -> 10 smelts and iron pick{end}; {presses} controller presses, no fixtures. Whole save matches.',flush=True)
