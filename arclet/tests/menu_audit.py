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
    'home':'', 'slots':'LEFT', 'gen':'A', 'keyboard':'A A', 'controls':'DOWN A UP A', 'seed':'LEFT LEFT', 'death':'LEFT LEFT B', 'world':'LEFT A',
    'craft':'LEFT A B', 'inventory':'LEFT A B RIGHT', 'pause':'LEFT A B LEFT',
    'multiplayer':'RIGHT', 'nearby':'RIGHT DOWN A', 'online':'RIGHT A',
    'practice':'RIGHT A UP A', 'join':'RIGHT A DOWN DOWN A',
    'checkpoint':'LEFT A B LEFT UP A DOWN A LEFT RIGHT',
    'settings':'DOWN A', 'awards':'DOWN DOWN DOWN A', 'help':'UP UP A',
    'instructions':'UP UP A A', 'guide':'UP UP A DOWN A', 'skins':'DOWN DOWN A',
    'about':'UP UP A DOWN DOWN A','credits':'UP UP A UP A',
    'leave':'LEFT A B LEFT UP A', 'discard':'LEFT A B LEFT UP A DOWN',
    'coordinates':'LEFT A B LEFT DOWN A A B B'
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
        ('skins','DOWN DOWN'), ('leave','LEFT A B LEFT UP'),
        ('pause_settings','LEFT A B LEFT DOWN'),
        ('pause_awards','LEFT A B LEFT DOWN DOWN'), ('guide','UP UP A DOWN'),
        ('home_settings','DOWN'), ('home_awards','DOWN DOWN DOWN')
    ):
        assert capture(name+'_before',route)==capture(name+'_back',route+' A B'),(display,name)
    assert capture('last_award','DOWN DOWN DOWN A UP')==capture(
        'wrap_award','DOWN DOWN DOWN A'+' DOWN'*14)
    capture('quit_confirmed','UP A',quitting=True)
    assert capture('leave_confirmed','LEFT A B LEFT UP A DOWN A')==capture('main_again','')
    assert capture('cancel_default','LEFT A B LEFT UP A A')==capture('main_row','LEFT A B LEFT UP')
    assert capture('save_return','LEFT A B LEFT UP UP A')==capture('playing','LEFT A B LEFT UP UP B')
    # Load a previously saved world. Cancelling must keep the active game,
    # and confirmed discard must leave the entire slot byte-identical.
    capture('discard_world','LEFT A')
    slot=out/display/'discard_world'/(b'map_a'.hex()+'.named')
    before=slot.read_bytes()
    capture('discard_world','LEFT A DOWN B LEFT UP A DOWN A')
    assert slot.read_bytes()==before
    capture('discard_world','LEFT A DOWN B LEFT UP UP A B LEFT UP A DOWN A')
    assert slot.read_bytes()!=before
    first=capture('read',cases['guide'])
    assert capture('read',cases['guide']+' LEFT')==first
    assert capture('read',cases['guide']+' RIGHT')!=first
    assert capture('read',cases['guide']+' RIGHT LEFT')==first
    previews=[capture('player',cases['skins']+' DOWN'*i) for i in range(4)]
    assert len(set(previews))==4
    badge=out/display/'player'/(b'#ach-skin'.hex()+'.named')
    capture('player',cases['skins']+' DOWN B')
    assert not badge.exists()
    capture('player',cases['skins']+' DOWN A')
    assert badge.read_bytes()==(1).to_bytes(4,'little')
    assert capture('player',cases['skins'])==previews[1]
    capture('player',cases['skins']+' DOWN B')
    assert capture('player',cases['skins'])==previews[1]
    assert capture('player','LEFT A')!=capture('default','LEFT A')
    fresh=capture('history',cases['awards'])
    history=out/display/'history'/(b'award_history'.hex()+'.named')
    history.write_bytes(bytes([1,0]))
    assert capture('history',cases['awards'])!=fresh
    assert capture('history',cases['awards']+' DOWN')==capture('second',cases['awards']+' DOWN')
    initial=capture('prefs','DOWN A')
    changed=capture('prefs','DOWN A A DOWN A UP')
    assert changed!=initial
    assert (out/display/'prefs'/(b'preferences'.hex()+'.named')).read_bytes()==bytes([3])
    assert capture('prefs','DOWN A')==changed
    print(display,len(captures),'distinct controller screens')
