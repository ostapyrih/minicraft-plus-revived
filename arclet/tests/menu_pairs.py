"""Compare title pixels, upstream Help content and actual Java turnPage behavior."""
import json,re,subprocess,sys,tempfile
from pathlib import Path
from PIL import Image

root=Path(__file__).resolve().parents[1]
client=root.parent/'src/client'
screens=client/'java/minicraft/screen'
assets=client/'resources/assets'
render=(root/'src/native_render.cpp').read_text()
locale=json.loads((assets/'localization/en-us.json').read_text())
title=(screens/'TitleDisplay.java').read_text()
keys=re.findall(r'new SelectEntry\("([^"]+)"',title)
helpkeys=[k for k in keys if '.help.' in k]
homekeys=[k for k in keys if k not in helpkeys and '.play.' not in k]
def labels(name):
    return re.findall(r'"([^"]+)"',render.split(name+'[] = {')[1].split('}')[0])
assert labels('home')==[locale[k] for k in homekeys]
assert labels('pause')==[locale[k] for k in re.findall(r'new SelectEntry\("([^"]+)"',
    (screens/'PauseDisplay.java').read_text()) if 'quests' not in k and 'exit_popup' not in k]
for i,ks in enumerate((helpkeys,re.findall(r'defaultSkins.add\("([^"]+)"',
                                          (screens/'SkinDisplay.java').read_text()))):
    assert re.findall(r'"([^"]+)"',render.split('names[]={')[1+i].split('}')[0])==[locale[k] for k in ks]

# Exercise the exact upstream navigation method with menu rendering stubbed out.
body=(screens/'BookDisplay.java').read_text().split('private void turnPage(int dir) {')[1].split('@Override')[0]
java='''class Oracle {
    static class Menu { boolean shouldRender; void updateSelectedEntry(Object o) {} }
    static class StringEntry { StringEntry(String text,int color) {} }
    static class Color { static int BLACK; }
    boolean showPageCount,hasTitle;
    int page,pageOffset;
    Menu[] menus;
    String[][] lines;
    private void turnPage(int dir) {'''+body+'''
    public static void main(String[] args) {
        Oracle o=new Oracle();
        int n=Integer.parseInt(args[0]);
        o.lines=new String[n][];
        o.menus=new Menu[n];
        for(int i=0;i<n;++i) o.menus[i]=new Menu();
        for(char key:args[1].toCharArray()){
            o.turnPage(key=='L'?-1:1);
            System.out.println(o.page);
        }
    }
}'''
sim=Path(sys.argv[1]).resolve()
packed=(root/'menu.bin').read_bytes()
index=re.findall(r'\{(\d+),(\d+)\}',(root/'src/generated/menuart.h').read_text())
# BookItem.getAllInstances uses the localized blank book and ResourcePackDisplay's antidous.txt.
for profile in (0,1):
    for k,text in enumerate((locale['minicraft.displays.book.default_book'],
                             (assets/'books/antidous.txt').read_text().replace(r'\0',' '))):
        start,n=map(int,index[8+profile*2+k])
        size=26*(11 if profile else 5)
        assert packed[start:start+n*size].replace(b'\0',b' ').split()==text.encode().split()
logo=Image.open(assets/'textures/gui/title.png').convert('RGBA')
def capture(keys):
    pad=d/'pad'
    pad.write_text('1 -\n'+''.join(f'{3*i} {k}\n{3*i+1} -\n' for i,k in enumerate(keys,1)))
    n=3*len(keys)+3
    subprocess.run([sim,'--display',display,'--buttons','core','--frames',str(n),
                    '--input',pad,'--snap',str(n),'--saves',d,'--out',d],
                    stdout=subprocess.DEVNULL,check=True)
    with Image.open(d/f'frame_{n:05d}.png') as im:return im.convert('RGB')
with tempfile.TemporaryDirectory() as work:
    d=Path(work)
    (d/'Oracle.java').write_text(java)
    subprocess.run(['javac',d/'Oracle.java'],check=True)
    for profile,display in enumerate(('mono','color')):
        scale=profile+1
        actual=capture([])
        for y in range(16):
            for x in range(120):
                r,g,b,a=logo.getpixel((x,y))
                if not profile: rgb=(255,)*3 if a and r>200 else (0,)*3
                else:
                    rgb=tuple((v>>s)<<(s) | v>>(8-s) for v,s in zip((r,g,b),(3,2,3))) if a else (0,)*3
                for dy in range(scale):
                    for dx in range(scale):
                        assert actual.getpixel(((x+(20 if profile else 4))*scale+dx,
                            (y+12*profile)*scale+dy))==rgb,(display,x,y)
        # Selection previews use the original front pose at 16px and the
        # corresponding hand-authored foreground mask on the Mono panel.
        sheet=Image.open(client/'resources/resources/textures/skins.png').convert('RGBA')
        masks=list(map(int,re.search(r'masks\[\]=\{([^}]+)',(root/'src/generated/menuart.h').read_text())[1].split(',')))
        for skin in range(4):
            preview=capture(['DOWN','DOWN','A']+['DOWN']*skin)
            if profile:
                for y in range(16):
                    for x in range(16):
                        r,g,b,a=sheet.getpixel((x,skin*32+y))
                        rgb=tuple((v>>s)<<s | v>>(8-s) for v,s in zip((r,g,b),(3,2,3))) if a else (0,)*3
                        assert preview.getpixel(((128+x)*2,y*2))==rgb,(skin,x,y)
            else:
                for y in range(8):
                    for x in range(8):
                        white=masks[skin*32+y] & (128>>x)
                        assert preview.getpixel((112+x,y))==((255,)*3 if white else (0,)*3)
        total=0
        for book,name in enumerate(('instructions','game_guide','about','credits')):
            start,n=map(int,index[4*profile+book])
            size=26*(11 if profile else 5)
            data=packed[start:start+n*size]
            assert data.replace(b'\0',b' ').split()==(assets/'books'/f'{name}.txt').read_bytes().split()
            path=['UP','UP','A']+['DOWN']*book+['A']
            sequence='L'+'R'*n+'LLR'
            expected=subprocess.check_output(['java','-cp',d,'Oracle',str(n),sequence],text=True)
            frames={0:capture(path).tobytes()}
            for move,page in zip(sequence,map(int,expected.split()),strict=True):
                path.append('LEFT' if move=='L' else 'RIGHT')
                frame=capture(path).tobytes()
                assert frames.setdefault(page,frame)==frame,(display,name,page)
            assert len(set(frames.values()))==n
            total+=n
        print(display,'PASS title, menu labels, all book words and',total,'pages with Java boundaries')
