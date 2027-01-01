"""Public controls, real harvest, craft, search and equip. No injected stock."""
from pathlib import Path
import struct,subprocess,sys,tempfile
from PIL import Image
sim=Path(sys.argv[1]).resolve()
source=Path(__file__).with_name('collect.input').read_text()
prefix=source[:source.index('67 RIGHT')]
for display in ('mono','color'):
    with tempfile.TemporaryDirectory() as work:
        root=Path(work)
        def run(tag,keys):
            path=root/tag
            path.mkdir()
            route=keys.split()
            n=69+3*len(route)
            f=path/'pad'
            f.write_text(prefix+''.join(f'{68+3*i} {key}\n{69+3*i} -\n' for i,key in enumerate(route)))
            subprocess.run([sim,'--input',f,'--display',display,'--buttons','core','--frames',str(n),
                            '--saves',path,'--out',path,'--snap',str(n)],check=True,stdout=subprocess.DEVNULL)
            data=(path/(b'map_a'.hex()+'.named')).read_bytes()
            body=data[7:] if data[2]==33 else data[2:]
            items=struct.unpack_from(f'<{body[18]}H',body,38)
            items+=(0,)*(207-len(items))  # Extended snapshots include the entire catalog.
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
        returned,newbag=run('returned','RIGHT DOWN A B RIGHT')
        assert returned==stock and newbag!=bag
        assert run('returned-use','RIGHT DOWN A B RIGHT UP A A')[0]==run('use-acorn2','RIGHT DOWN A A')[0]
        assert run('cancel-drop','RIGHT UP RIGHT A')==run('selected','RIGHT UP')
        for tag,keys,n in [('one','RIGHT UP RIGHT DOWN A',1),('stack','RIGHT UP RIGHT UP A',2),('hand','RIGHT UP A A+B DOWN A',1)]:
            actual,_=run(tag,keys)
            assert actual[:9]+actual[10:]==stock[:9]+stock[10:] and actual[9]==stock[9]-n,(tag,actual[:10])
        # Cold reopen before the Java pickup delay. The floor item must survive
        # including its quantity, position, depth and launch seed.
        def floor():
            data=(root/'stack'/(b'map_a'.hex()+'.named')).read_bytes()
            end=2+int.from_bytes(data[:2],'little')
            assert data[end-13:end-10]==bytes([1,9,2])
            return data[end-12:end-2],int.from_bytes(data[end-2:end],'little')
        launch,age=floor()
        pad=root/'reopen'
        pad.write_text('1 -\n2 LEFT\n3 -\n5 A\n6 -\n')
        subprocess.run([sim,'--input',pad,'--display',display,'--buttons','core','--frames','10',
                        '--saves',root/'stack','--out',root/'stack'],check=True,stdout=subprocess.DEVNULL)
        same,older=floor()
        assert launch==same and age<older<=30,(age,older)
        # Close the last three pixels so the Java 12-pixel ray lands ahead.
        after,_=run('planted','RIGHT DOWN A DOWN A')
        assert after[3]+1==stock[3] and after[:3]+after[4:]==stock[:3]+stock[4:]
        print(display,'PASS sorted plank recipe, occupied stacks, search, equip, return, plant, drop one/stack/held and cold floor resume')
