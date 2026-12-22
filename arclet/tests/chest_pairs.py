"""Chest stack summation vs the actual upstream Inventory.count, including nonstackable tool copies."""
import subprocess,itertools
from mechanics import H,method
from native_build import source_args
SYMBOL='minicraft.item.Inventory#count(Item)'
def run(t,stats):
    java=t/'CountCase.java'
    source="""import java.util.*;class CountCase{
static class Item{int k;Item(int n){k=n;}boolean equals(Item i){return i!=null&&i.k==k&&getClass()==i.getClass();}}
static class StackableItem extends Item{int count;StackableItem(int k,int n){super(k);count=n;}boolean stacksWith(Item i){return equals(i);}}
ArrayList<Item> items=new ArrayList<>();RULE
public static void main(String[] args){try(var sc=new Scanner(System.in)){while(sc.hasNext()){
var c=new CountCase();int a=sc.nextInt(),b=sc.nextInt(),q=sc.nextInt();
if(a>0)c.items.add(new StackableItem(0,a));if(b>0)c.items.add(new StackableItem(0,b));
c.items.add(new Item(1));c.items.add(new Item(1));
Item given=q==0?new StackableItem(0,1):q==1?new Item(1):q==2?new StackableItem(2,1):null;
System.out.println(c.count(given));}}}}"""
    java.write_text(source.replace('RULE',method('item/Inventory.java','public int count(Item given)')))
    exe=t/'count';subprocess.run(['c++','-std=c++17','-O2',*source_args(),H/'chest_count_driver.cpp','-o',exe],check=True)
    inputs=[f'{a} {b} {q}' for a,b,q in itertools.product((0,1,42,65535),(0,3,65535),range(4))]
    data='\n'.join(inputs)+'\n';a=subprocess.check_output(['java',java],input=data,text=True).splitlines();b=subprocess.check_output([exe],input=data,text=True).splitlines();assert len(a)==len(b)==len(inputs) and a==b
    stats['chestCount']=len(inputs);return len(inputs)
