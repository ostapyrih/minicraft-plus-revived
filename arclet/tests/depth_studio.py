"""From a fresh local slot, visit all three caves via controls, restart at the bottom, return home."""
from pathlib import Path
import tempfile,subprocess,sys
H=Path(__file__).resolve().parent
sim=Path(sys.argv[1]).resolve()
def run(root,profile,name,keys):
    actions=[]
    frame=3
    for k in keys:
        duration=1 if k=='A' else 5
        actions.extend([f'{frame} {k}',f'{frame+duration} -'])
        frame+=duration+2
    pad=root/(name+'.input');pad.write_text('\n'.join(actions)+'\n')
    subprocess.run([sim,'--display',profile,'--buttons','core','--frames',str(frame+5),
                    '--saves',root,'--input',pad],check=True)
    raw=(root/('map_a'.encode().hex()+'.named')).read_bytes()
    # Read the first actor directly from the actual checked-in little-endian v3 save schema.
    n=int.from_bytes(raw[:2],'little');wire=raw[2:2+n];assert len(wire)==n
    if wire[0]==33:wire=wire[5:]
    assert wire[:2]==bytes((29,1))
    return (int.from_bytes(wire[23:25],'little',signed=True),int.from_bytes(wire[25:27],'little',signed=True),wire[29])
with tempfile.TemporaryDirectory() as work:
    for profile in ('mono','color'):
        p=Path(work)/profile;p.mkdir()
        # At x=1 face stairs then A, x=5 face second, y=3 face third. Nothing injected/teleported.
        descend=['LEFT','A','RIGHT','A',*['RIGHT']*3,'A',*['DOWN']*3,'A']
        assert run(p,profile,'down',descend)==(6,4,3),profile
        assert run(p,profile,'resume',['LEFT','A'])==(6,4,3)
        assert (p/(b'#ach-lowest_caves'.hex()+'.named')).read_bytes()==(1).to_bytes(4,'little')
        # A mob now survives leaving the gold floor. Fight through the
        # occupied corridor, then face and use the next staircase.
        assert run(p,profile,'return',['LEFT','A','A',*['UP']*3,*['A']*9,'UP','A',*['LEFT']*3,'A'])==(2,0,0),profile
        print(f'PASS {profile}: fresh world surface -> iron -> gold -> gem, save/reopen, round trip to surface.')
