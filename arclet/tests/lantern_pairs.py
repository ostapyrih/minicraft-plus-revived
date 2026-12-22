"""Actual Lantern/Player methods; actual Level.isLight with upstream broad-phase candidate query stubbed."""
import itertools,subprocess
from mechanics import H,J,method
from native_build import source_args
LAN='minicraft.entity.furniture.Lantern#getLightRadius()';PLAYER='minicraft.entity.mob.Player#getLightRadius()'
def run(t,stats):
    java=t/'LampCases.java';text='''import java.util.*;import java.util.function.Predicate;
class LampCases{
 static class Entity{int x,y; public int getLightRadius(){return 0;}}
 static class Furniture extends Entity{int light;public int getLightRadius(){return light;}}
 static class Lantern extends Furniture{TYPES Type type;LR}
 static class Item{}static class FurnitureItem extends Item{Furniture furniture=new Furniture();}
 static class Player{Item activeItem;PR}
 static class Tile{}static class TorchTile extends Tile{}static class Rectangle{static int CENTER_DIMS=1;Rectangle(int a,int b,int c,int d,int e){}}
 static class Level{boolean torch;List<Entity> candidates=new ArrayList<>();List<Tile> getAreaTiles(int x,int y,int r){return torch?List.of(new TorchTile()):List.of();}
 List<Entity> getEntitiesInRect(Predicate<Entity> p,Rectangle r){List<Entity>a=new ArrayList<>();for(var e:candidates)if(p.test(e))a.add(e);return a;}CHECK}
 public static void main(String[] args){var in=new Scanner(System.in);while(in.hasNext()){
 String op=in.next();int f=in.nextInt(),k=in.nextInt(),x=in.nextInt(),y=in.nextInt(),torch=in.nextInt();
 if(op.equals("P")){var p=new Player();if(f==1)p.activeItem=new Item();if(f==2){var i=new FurnitureItem();i.furniture.light=k;p.activeItem=i;}System.out.println(p.getLightRadius());}
 else{var l=new Lantern();l.type=Lantern.Type.values()[k-1];if(op.equals("L")){System.out.println(l.getLightRadius());continue;}
 var level=new Level();level.torch=torch!=0;l.x=x*16+8;l.y=y*16+8;if(f!=0)level.candidates.add(l);System.out.println(level.isLight(0,0)?1:0);}
 }}}'''
    # enum includes the original title, light radius and sprite offset from pinned main.
    src=(J/'entity/furniture/Lantern.java').read_text();i=src.index('public enum Type');j=src.index('public Lantern.Type type',i)
    text=text.replace('TYPES',src[i:j]).replace('LR',method('entity/furniture/Lantern.java','public int getLightRadius()')).replace('PR',method('entity/mob/Player.java','public int getLightRadius()')).replace('CHECK',method('level/Level.java','public boolean isLight(int x, int y)'));java.write_text(text)
    args=[('L',0,k,0,0,0) for k in (1,2,3)]+[('P',f,k,0,0,0) for f,k in itertools.product(range(3),(-1,0,4,5,6,9,12,15,28))]
    args += [('S',f,k,x,y,torch) for f,k,x,y,torch in itertools.product((0,1),(1,2,3),(-15,-14,-13,-11,-8,-7,0,7,8,11,13,14,15),(-14,-8,0,5,7,8,14),(0,1))]
    inputs=''.join(' '.join(map(str,row))+'\n' for row in args);exe=t/'lamp-driver';subprocess.run(['c++','-std=c++17','-O2',*source_args(),H/'lantern_driver.cpp','-o',exe],check=True)
    j=subprocess.check_output(['java',java],input=inputs,text=True).splitlines();n=subprocess.check_output([exe],input=inputs,text=True).splitlines()
    assert len(args)==len(j)==len(n)
    for row,a,b in zip(args,j,n):assert a==b,(row,a,b)
    for kind in ('L','P'):stats['light'+kind]=sum(r[0]==kind for r in args)
    print(f'{len(args)} Lantern/Player radius and Level.isLight narrow-phase cases. Native uses same-floor tile-indexed candidates, not the Java mixed-unit rectangle broad phase.')
    return len(args)
