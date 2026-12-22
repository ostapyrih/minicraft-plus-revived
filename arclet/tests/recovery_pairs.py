"""Partial: natural death chest source's cloning/touch transfer. No claim for despawn/particles/score."""
import itertools,subprocess
from mechanics import H,method
from native_build import source_args
TARGET='entity/furniture/DeathChest.java'
def run(t,stats):
    src='''import java.util.*;
class Oracle {
 static class Entity{int x,y;}
 static class Player extends Entity{Inventory inv=new Inventory(); Inventory getInventory(){return inv;}}
 static class Item{int id,n; Item(int i,int q){id=i;n=q;} Item copy(){return new Item(id,n);}}
 static class Inventory{ArrayList<Item> items=new ArrayList<>();ArrayList<Item> getItems(){return new ArrayList<>(items);}
  void removeItem(Item i){items.remove(i);} Item add(Item it){items.add(it);return null;}
  int total(int id){return items.stream().filter(x->x.id==id).mapToInt(x->x.n).sum();}}
 static class Game{static List<String> notifications=new ArrayList<>();}
 static class Localization{static String getLocalized(String s){return s;}}
 static class DeathChest extends Entity {
  Inventory inventory=new Inventory();boolean removed;void remove(){removed=true;} DeathChest(){}
  CTOR
  TOUCH
 }
 public static void main(String[] args){try(var r=new Scanner(System.in)){while(r.hasNextInt()){
  int l=r.nextInt(),h=r.nextInt(),a=r.nextInt(),b=r.nextInt(),p=r.nextInt();
  var victim=new Player();victim.x=11;victim.y=-3;
  if(l>0)victim.inv.add(new Item(1,l));if(h>0)victim.inv.add(new Item(2,h));
  var c=new DeathChest(victim);if(c.x!=11||c.y!=-3)throw new Error();
  var visitor=new Player();if(a>0)visitor.inv.add(new Item(1,a));if(b>0)visitor.inv.add(new Item(2,b));
  c.touchedBy(p>0?visitor:new Entity());
  System.out.printf("%d %d %d %d %d%n",visitor.inv.total(1),visitor.inv.total(2),c.inventory.total(1),c.inventory.total(2),c.removed?1:0);
 }}}}'''
    j=t/'Oracle.java';j.write_text(src.replace('CTOR',method(TARGET,'public DeathChest(Player player)')).replace('TOUCH',method(TARGET,'public void touchedBy(Entity other)')))
    exe=t/'grave-pairs';subprocess.run(['c++','-std=c++17','-O2',*source_args(),H/'recovery_pairs.cpp','-o',exe],check=True)
    cases=[row for row in itertools.product((0,1,7,1300),(0,1,23),(0,4,50),(0,1,6),(0,1)) if any(row[:2])]
    args=''.join(' '.join(map(str,row))+'\n' for row in cases)
    java=subprocess.check_output(['java',j],input=args,text=True);native=subprocess.check_output([exe],input=args,text=True)
    assert java==native
    print(f'{len(cases)} available-capacity cases for actual Java DeathChest(Player)/touchedBy vs shared native recovery; no claim for score, despawn or inventory representation.')
    return len(cases)
if __name__=='__main__':
    import tempfile
    from pathlib import Path
    with tempfile.TemporaryDirectory() as d:run(Path(d),{})
