"""Public controls, real harvest, craft, search and equip. No injected stock."""
from pathlib import Path
import struct,subprocess,sys,tempfile
from PIL import Image
sim=Path(sys.argv[1]).resolve()
source=Path(__file__).with_name('mono.input').read_text()
prefix=source[:source.index('35 RIGHT')]
for display in ('mono','color'):
    with tempfile.TemporaryDirectory() as work:
        root=Path(work)
        def run(tag,keys):
            path=root/tag
            path.mkdir()
            route=keys.split()
            n=37+3*len(route)
            f=path/'pad'
            f.write_text(prefix+''.join(f'{36+3*i} {key}\n{37+3*i} -\n' for i,key in enumerate(route)))
            subprocess.run([sim,'--input',f,'--display',display,'--buttons','core','--frames',str(n),
                            '--saves',path,'--out',path,'--snap',str(n)],check=True,stdout=subprocess.DEVNULL)
            data=(path/(b'map_a'.hex()+'.named')).read_bytes()
            body=data[7:] if data[2]==33 else data[2:]
            items=struct.unpack_from(f'<{body[18]}H',body,38)
            with Image.open(path/f'frame_{n:05d}.png') as im:return items,im.tobytes()
        stock,bag=run('bag','RIGHT')
        assert stock[9]==2 and stock[3]>0,stock[:10]
        # Up wraps to the last occupied item. The keyboard's P is key 18.
        search='UP+B DOWN '+'RIGHT '*8+'A '+'LEFT '*8+'UP A'
        assert run('plank','RIGHT UP')==run('search','RIGHT '+search)
        # A occurs in both acorn and plank. Follow the match list in both
        # directions, then equip and use the selected result by item ID.
        query='RIGHT UP+B RIGHT RIGHT RIGHT A LEFT LEFT LEFT A'
        first=run('first-match',query)
        second=run('next-match',query+' RIGHT+B')
        assert first!=second
        assert run('wrapped-match',query+' RIGHT+B RIGHT+B')==first
        assert run('back-match',query+' LEFT+B')==second
        assert run('cancel-edit',query+' UP+B B')==first
        assert run('use-match',query+' A A')==run('use-acorn','RIGHT DOWN A A')
        before,held=run('held','RIGHT DOWN A')
        assert before==stock and held!=bag
        assert run('returned','RIGHT DOWN A B RIGHT')==(stock,bag)
        after,_=run('planted','RIGHT DOWN A A')
        assert after[3]+1==stock[3] and after[:3]+after[4:]==stock[:3]+stock[4:]
        print(display,'PASS sorted plank recipe, occupied stacks, search, equip, return and plant')
