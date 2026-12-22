from native_build import source_args
"""Differential Java methods on controlled ore, RNG, tool and entity fixtures."""
import subprocess,re,itertools
from mechanics import H,method
pairs={
'O':('minicraft.level.tile.OreTile#hurt(Level,int,int,int)','rules::oreHurt','level/tile/OreTile.java','public void hurt(Level level, int x, int y, int dmg)'),
'D':('minicraft.item.ToolItem#isDepleted()','rules::depleted','item/ToolItem.java','public boolean isDepleted()'),
'P':('minicraft.item.ToolItem#payDurability()','rules::spend','item/ToolItem.java','public boolean payDurability()'),
'G':('minicraft.item.ToolItem#getDamage()','rules::damage','item/ToolItem.java','public int getDamage()'),
'T':('minicraft.item.ToolItem#getAttackDamageBonus(Entity)','rules::attackBonus','item/ToolItem.java','public int getAttackDamageBonus(Entity e)'),
'A':('minicraft.entity.mob.Player#getAttackDamage(Entity)','rules::playerDamage','entity/mob/Player.java','private int getAttackDamage(Entity e)'),
}
def run(t,stats):
    program=r'''import java.util.*;class OreTest{
static boolean creative,award;static class Game{static boolean isMode(String n){return creative;}}
static class Rand{int a,b,index;int nextInt(int n){return (index++==0?a:b)%n;}}
static class Sound{static void play(String n){}} static class Color{static int RED;}
static class SmashParticle{SmashParticle(int a,int b){}}static class TextParticle{TextParticle(String t,int a,int b,int c){}}
static class AchievementsDisplay{static void setAchievement(String n,boolean b){award=b;}}
static class Tiles{static int get(String n){return n.equals("Cloud")?1:0;}}static class Items{static String get(String s){return s;}}
enum OreType{Iron("iron"),Gem("gem"),Cloud("cloud");String drop;OreType(String s){drop=s;}String getOre(){return drop;}}
static class Level{int data,r=-1,drop;void add(Object n){}int getData(int x,int y){return data;}void setData(int x,int y,int n){data=n;}
void setTile(int x,int y,int t){r=t;data=0;}void dropItem(int x,int y,int qty,String item){drop=qty;}}
static class OreTile{OreType type;Rand random=new Rand();RULE_O}
enum ToolType{Shovel(34),Hoe(30),Sword(52),Pickaxe(38),Axe(34),Bow(30),Claymore(44),Shears(42);int durability;ToolType(int d){durability=d;}}
static class Entity{}static class Mob extends Entity{}static class Item{}
static class ToolItem extends Item{ToolType type;int level,dur,damage;Rand random=new Rand(); RULE_D RULE_P RULE_G RULE_T}
static class Player{Rand random=new Rand();Item activeItem;RULE_A}
static int bit(boolean x){return x?1:0;}
public static void main(String[] args){try(Scanner sc=new Scanner(System.in)){while(sc.hasNext()){
String op=sc.next();int a=sc.nextInt(),b=sc.nextInt(),c=sc.nextInt(),d=sc.nextInt(),e=sc.nextInt(),f=sc.nextInt(),g=sc.nextInt();
creative=c!=0;award=false;
if(op.equals("O")){OreTile o=new OreTile();o.type=d!=0?OreType.Cloud:e!=0?OreType.Gem:OreType.Iron;o.random.a=f;o.random.b=g;Level l=new Level();l.data=a;o.hurt(l,0,0,b);System.out.println(l.data+" "+l.r+" "+l.drop+" "+bit(award));continue;}
ToolItem tool=new ToolItem();tool.type=ToolType.values()[0];tool.dur=a;
if(op.equals("D")){tool.type.durability=b;System.out.println(bit(tool.isDepleted()));}
if(op.equals("P")){boolean ok=tool.payDurability();System.out.println(bit(ok)+" "+tool.dur);}
if(op.equals("G")){tool.damage=a*5+10;tool.random.a=f;System.out.println(tool.getDamage());}
if(op.equals("T")||op.equals("A")){tool.type=ToolType.values()[a];tool.dur=d;tool.level=b;tool.random.a=f;Entity entity=e==0?new Entity():new Mob();Player player=new Player();player.random.a=g;player.activeItem=tool;
int attack=op.equals("T")?tool.getAttackDamageBonus(entity):player.getAttackDamage(entity);System.out.println(attack+" "+tool.dur);}
}}}}'''
    src=re.sub(r'RULE_([ODPGTA])',lambda m:method(*pairs[m.group(1)][2:]),program)
    j=t/'OreTest.java';j.write_text(src);cc=t/'native-ore-tools'
    subprocess.run(['c++','-std=c++17',*source_args(),'-O2',str(H/'ore_tools_driver.cpp'),'-o',cc],check=True)
    corpus=[]
    def add(op,*v):corpus.append(op+' '+' '.join(str(x) for x in v))
    for prior,dmg,creative,kind,hard,drop in itertools.product((0,18,40),(0,1,16),(0,1),('iron','gem','cloud'),(0,3,9),(0,1)):add('O',prior,dmg,creative,int(kind=='cloud'),int(kind=='gem'),hard,drop)
    for dur in (-1,0,1,5):
        for cost in (0,34):add('D',dur,cost,0,0,0,0,0)
        for creative in (0,1):add('P',dur,0,creative,0,0,0,0)
    for lvl,roll in itertools.product(range(5),(0,1,4)):add('G',lvl,0,0,0,0,roll,0)
    for op,tpe,lvl,create,dur,mob in itertools.product(('T','A'),range(8),range(5),(0,1),(0,1,5),(0,1)):
        add(op,tpe,lvl,create,dur,mob,7,3)
    serialized='\n'.join(corpus)+'\n'
    gold=subprocess.check_output(['java',str(j)],input=serialized,text=True).splitlines()
    native=subprocess.check_output([str(cc)],input=serialized,text=True).splitlines()
    assert len(gold)==len(native)==len(corpus)
    for i,(a,b) in enumerate(zip(gold,native)):
        assert a==b,(corpus[i],a,b)
        k='tool'+corpus[i][0];stats[k]=1+stats.get(k,0)
    return len(corpus)
