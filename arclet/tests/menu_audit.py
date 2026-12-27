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
    'checkpoint':'A A B LEFT DOWN A A RIGHT'
}
for display in ('mono','color'):
    captures=set()
    for name,sequence in cases.items():
        d=out/display/name
        d.mkdir(parents=True,exist_ok=True)
        actions=sequence.split()
        pad=d/'pad'
        pad.write_text('1 -\n'+''.join(f'{3*i} {key}\n{3*i+1} -\n' for i,key in enumerate(actions,1)))
        n=3*len(actions)+3
        subprocess.run([sim,'--display',display,'--buttons','core','--frames',str(n),'--input',pad,
                        '--snap',str(n),'--saves',d,'--out',d],stdout=subprocess.DEVNULL,check=True)
        with Image.open(d/f'frame_{n:05d}.png') as im:
            assert im.size==((128,64) if display=='mono' else (320,240))
            rgb=im.convert('RGB')
            colors=rgb.getcolors(maxcolors=rgb.width*rgb.height)
            assert len(colors)==2 if display=='mono' else len(colors)>=2
            assert rgb.tobytes() not in captures,(display,name)
            captures.add(rgb.tobytes())
    print(display,len(captures),'distinct controller screens')
