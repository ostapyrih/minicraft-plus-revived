"""One real attack. Check the original mirrored HUD slash and five-tick expiry."""
from pathlib import Path
import tempfile,subprocess,sys
from PIL import Image
root=Path(__file__).resolve().parents[2]
hud=Image.open(root/'src/client/resources/assets/textures/gui/hud.png').convert('RGBA')
with tempfile.TemporaryDirectory() as work:
    for panel in ('mono','color'):
        mono=panel=='mono'
        scale=2 if mono else 1
        x,y=(64,30) if mono else (80,60)
        # Player.render DOWN uses (3,0) with mirror flags 2 and 3.
        pixels={(x+(15-i if flip else i)//scale,y+(7-j)//scale)
                for flip in range(2) for i in range(8) for j in range(8)
                if hud.getpixel((24+i,j))[3]}
        frames=[]
        for attack in (False,True):
            d=Path(work)/panel/str(attack)
            d.mkdir(parents=True)
            pad=d/'pad'
            pad.write_text('1 -\n2 LEFT\n3 -\n5 A\n6 -\n9 DOWN\n15 -\n'+('16 A\n17 -\n' if attack else ''))
            subprocess.run([sys.argv[1],'--display',panel,'--buttons','core','--frames','20',
                '--input',pad,'--saves',d,'--out',d,'--snap','17,18,19'],check=True,stdout=subprocess.DEVNULL)
            frames.append([Image.open(d/f'frame_{n:05d}.png').convert('RGB') for n in (17,18,19)])
        def sample(im,p):
            return im.getpixel(p if mono else (2*p[0],2*p[1]))
        for t in (0,1,2):
            on={p for p in pixels if sample(frames[1][t],p)!=sample(frames[0][t],p)}
            if t==2:assert not on,(panel,on)
            else:
                assert on and all(min(sample(frames[1][t],p))>210 for p in pixels),(panel,on)
        print('PASS',panel,'attack mask and expiry')
