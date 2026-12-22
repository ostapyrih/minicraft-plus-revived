"""Call actual ArmorItem.interactOn with the real stack/stamina delegates and Java armor definitions."""
import itertools,re,subprocess
from mechanics import H,J,method
from native_build import source_args
SYMBOL='minicraft.item.ArmorItem#interactOn(Tile,Level,int,int,Player,Direction)'
def run(t,stats):
    java=t/'ArmorCases.java'
    source=(J/'item/ArmorItem.java').read_text()
    weights=dict((int(rank),weight)for weight,rank in re.findall(r'armor"\), ([\d.]+f), (\d)\)',source))
    assert set(weights)==set(range(1,6))
    code="""import java.util.*;class ArmorCases{
static class Game{static boolean creative;static boolean isMode(String n){return creative;}}
static class Tile{} static class Direction{} static class Level{} enum PotionType{Energy}
static class StackableItem{int count;STACK}
static class Player{static final int maxArmor=100;int armor,stamina,buffer,imm;ArmorItem curArmor;Map<PotionType,Integer> potioneffects=new HashMap<>();PAY}
static class ArmorItem extends StackableItem{float armor;int staminaCost=9,rank;ArmorItem(int l){rank=l;armor=new float[]{WEIGHTS}[l];}USE}
public static void main(String[] args){try(var r=new Scanner(System.in)){while(r.hasNext()){
var gear=new ArmorItem(r.nextInt());int old=r.nextInt();var p=new Player();if(old!=0)p.curArmor=new ArmorItem(old);
p.armor=r.nextInt();p.buffer=r.nextInt();p.imm=r.nextInt();gear.count=r.nextInt();p.stamina=r.nextInt();Game.creative=r.nextInt()!=0;
if(r.nextInt()!=0)p.potioneffects.put(PotionType.Energy,10);boolean ok=gear.interactOn(null,null,0,0,p,null);
System.out.println((ok?1:0)+" "+gear.count+" "+p.stamina+" "+(p.curArmor==null?0:p.curArmor.rank)+" "+p.armor+" "+p.buffer+" "+p.imm);
}}}}"""
    code=code.replace('WEIGHTS',','.join(['0']+[weights[i]for i in range(1,6)]))
    for k,file,sig in [('PAY','entity/mob/Player.java','public boolean payStamina(int cost)'),('STACK','item/StackableItem.java','protected boolean interactOn(boolean subClassSuccess)'),('USE','item/ArmorItem.java','public boolean interactOn(Tile tile, Level level, int xt, int yt, Player player, Direction attackDir)')]:
        code=code.replace(k,method(file,sig))
    java.write_text(code);exe=t/'armor'
    subprocess.run(['c++','-std=c++17','-O2',*source_args(),H/'armor_driver.cpp','-o',exe],check=True)
    rows=[' '.join(map(str,(rank,*old,imm,count,st,creative,energy)))
          for rank,old,imm,count,st,creative,energy in itertools.product(range(1,6),[(0,0,0),(1,1,1),(3,39,2)],(0,8),(1,4),(0,1,8,9,10),(0,1),(0,1))]
    entire='\n'.join(rows)+'\n';a=subprocess.check_output(['java',java],input=entire,text=True).splitlines()
    b=subprocess.check_output([exe],input=entire,text=True).splitlines();assert len(a)==len(b)==len(rows)
    for row,j,n in zip(rows,a,b):assert j==n,(row,j,n)
    stats['armorEquip']=len(rows);return len(rows)
