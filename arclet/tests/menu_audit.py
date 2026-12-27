"""Audit the pinned Java screen inventory and capture both controller paths."""
from pathlib import Path
import re, subprocess, sys
from PIL import Image

root=Path(__file__).resolve().parents[1]
screens=root.parent/'src/client/java/minicraft/screen'
sim,out=map(lambda name:Path(name).resolve(),sys.argv[1:3])
out.mkdir(parents=True,exist_ok=True)
inventory=sorted(f.stem for f in screens.glob('*.java'))
report=(root/'docs/menu-audit.md').read_text()
assert all(key in report for key in inventory),[key for key in inventory if key not in report]
for menu in ('TitleDisplay','PauseDisplay'):
    keys=re.findall(r'new SelectEntry\("([^"]+)"', (screens/(menu+'.java')).read_text())
    print(menu,keys)
print('Audited',len(inventory),'Java screen classes')
cases={
    'home':'', 'slots':'A', 'seed':'A LEFT', 'death':'A LEFT B', 'world':'A A',
    'craft':'A A B', 'inventory':'A A B RIGHT', 'pause':'A A B LEFT',
    'multiplayer':'DOWN A', 'nearby':'DOWN A DOWN A', 'online':'DOWN A A',
    'practice':'DOWN A A UP A', 'join':'DOWN A A DOWN DOWN A',
    'checkpoint':'A A B LEFT DOWN A A A RIGHT',
    'settings':'DOWN DOWN A', 'awards':'DOWN DOWN DOWN A', 'help':'UP UP A',
    'controls':'UP UP A A', 'guide':'UP UP A DOWN A', 'quit':'UP A',
    'leave':'A A B LEFT DOWN A', 'saved':'A A B LEFT DOWN DOWN A',
    'coordinates':'A A B LEFT DOWN DOWN DOWN A A B B'
}
for display in ('mono','color'):
    captures=set()
    def capture(name,sequence,*,quitting=False):
        d=out/display/name
        d.mkdir(parents=True,exist_ok=True)
        actions=sequence.split()
        pad=d/'pad'
        pad.write_text('1 -\n'+''.join(f'{3*i} {key}\n{3*i+1} -\n' for i,key in enumerate(actions,1)))
        n=3*len(actions)+3
        result=subprocess.run([sim,'--display',display,'--buttons','core','--frames',str(n),'--input',pad,
                        '--snap',str(n),'--saves',d,'--out',d],capture_output=True,text=True,check=True)
        if quitting:
            assert f'exit code 0 after {n-3} frames' in result.stdout+result.stderr
            return
        with Image.open(d/f'frame_{n:05d}.png') as im:
            assert im.size==((128,64) if display=='mono' else (320,240))
            rgb=im.convert('RGB')
            colors=rgb.getcolors(maxcolors=rgb.width*rgb.height)
            assert len(colors)==2 if display=='mono' else len(colors)>=2
            return rgb.tobytes()
    for name,sequence in cases.items():
        frame=capture(name,sequence)
        assert frame not in captures,(display,name)
        captures.add(frame)
    for name,route in (
        ('quit','UP'), ('leave','A A B LEFT DOWN'),
        ('pause_settings','A A B LEFT DOWN DOWN DOWN'),
        ('pause_awards','A A B LEFT UP'), ('guide','UP UP A DOWN'),
        ('home_settings','DOWN DOWN'), ('home_awards','DOWN DOWN DOWN')
    ):
        assert capture(name+'_before',route)==capture(name+'_back',route+' A B'),(display,name)
    assert capture('last_award','DOWN DOWN DOWN A UP')==capture(
        'wrap_award','DOWN DOWN DOWN A'+' DOWN'*13)
    capture('quit_confirmed','UP A A',quitting=True)
    assert capture('leave_confirmed','A A B LEFT DOWN A A')==capture('main_again','')
    fresh=capture('history',cases['awards'])
    history=out/display/'history'/(b'award_history'.hex()+'.named')
    history.write_bytes(bytes([1,0]))
    assert capture('history',cases['awards'])!=fresh
    assert capture('history',cases['awards']+' DOWN')==capture('second',cases['awards']+' DOWN')
    initial=capture('prefs','DOWN DOWN A')
    changed=capture('prefs','DOWN DOWN A A DOWN A UP')
    assert changed!=initial
    assert (out/display/'prefs'/(b'preferences'.hex()+'.named')).read_bytes()==bytes([3])
    assert capture('prefs','DOWN DOWN A')==changed
    print(display,len(captures),'distinct controller screens')
