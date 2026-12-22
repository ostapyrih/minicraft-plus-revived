from native_build import source_args
"""Run selected Java method bodies verbatim with deterministic recording boundaries.
Original method text is read from the pinned Java sources. No copied Java rule/pseudocode.
Build unrelated presentation dependencies as bounded fakes; compare gameplay return + writes.
"""
import random,re,shutil,subprocess
from pathlib import Path
from rules import J
H=Path(__file__).parent
def method(rel,signature):
    s=(J/rel).read_text();p=s.index(signature);start=s.index('{',p)
    # This subset has balanced braces outside strings/comments in the selected original methods.
    depth=1
    for j in range(start+1,len(s)):
        depth+=(s[j]=='{')-(s[j]=='}')
        if not depth:return s[p:j+1]
    raise ValueError(signature)
symbols={
 'K':('level/tile/HardRockTile.java','public void hurt(Level level, int x, int y, int dmg)'),
 'k':('level/tile/HardRockTile.java','public boolean tick(Level level, int xt, int yt)'),
 'T':('level/tile/TreeTile.java','public void hurt(Level level, int x, int y, int dmg)'),
 'R':('level/tile/RockTile.java','public void hurt(Level level, int x, int y, int dmg)'),
 't':('level/tile/TreeTile.java','public boolean tick(Level level, int xt, int yt)'),
 'r':('level/tile/RockTile.java','public boolean tick(Level level, int xt, int yt)'),
 'H':('entity/mob/Mob.java','protected void doHurt(int damage, Direction attackDir)'),
 'L':('entity/mob/Mob.java','public void heal(int heal)'),
 'S':('entity/mob/Player.java','public boolean payStamina(int cost)'),
 'E':('item/FoodItem.java','public boolean interactOn(Tile tile, Level level, int xt, int yt, Player player, Direction attackDir)'),
 }
def source():
    head="""import java.util.*;class Mech{
static boolean creative,hard,woodcutter;
static class Game{static boolean isMode(String s){return creative;}}
static class Settings{static Object get(String s){return hard?"minicraft.settings.difficulty.hard":"normal";}}
static class AchievementsDisplay{static void setAchievement(String s,boolean b){woodcutter=b;}}
static class Sound{static void play(String s){}}static class Color{static int RED,GREEN;}static class SmashParticle{SmashParticle(int a,int b){}}static class TextParticle{TextParticle(String t,int x,int y,int c){}}
static class Items{static int get(String n){return List.of("Apple","Wood","Acorn","Stone","Coal").indexOf(n);}}
static class Tiles{static int get(String n){return List.of("grass","dirt","ashed dirt").indexOf(n.toLowerCase(Locale.ROOT));}}
static class Level{int depth;int data,replace=-1;ArrayList<String>drops=new ArrayList<>();void add(Object p){}
void dropItem(int x,int y,int i){dropItem(x,y,1,1,i);}void dropItem(int x,int y,int n,int i){dropItem(x,y,n,n,i);}void dropItem(int x,int y,int a,int b,int i){drops.add(i+":"+a+":"+b);}
int getData(int x,int y){return data;}void setData(int x,int y,int v){data=v;}void setTile(int x,int y,int t){replace=t;data=0;}}
static class Tile{}static class Direction{int x,y;int getX(){return x;}int getY(){return y;}}
enum PotionType{Energy}
static class Base{int count; INTERACT }
static class Player{static int baseHealth=10,extraHealth=0,maxHunger=10;int stamina,hunger;Map<PotionType,Integer>potioneffects=new HashMap<>();
PAY}
static class Food extends Base{int feed;int staminaCost=2;EAT}
static class Hand{int roll;int nextInt(int n){return Math.floorMod(roll,n);}}
static class Tree{Hand random=new Hand();TREE TICK}
static class HardRock{HARDROCK HTICK}
static class Rock{boolean dropCoal;int maxHealth=50,damage;Hand random=new Hand();ROCK RTICK}
static class Mob{int health,hurtTime,xKnockback,yKnockback,x,y;boolean removed;Level level=new Level();boolean isRemoved(){return removed;}
HURT HEAL}
static int bit(boolean b){return b?1:0;}
public static void main(String[] args){try(var sc=new Scanner(System.in)){
while(sc.hasNext()){String op=sc.next();int a=sc.nextInt(),b=sc.nextInt(),c=sc.nextInt(),d=sc.nextInt(),e=sc.nextInt(),f=sc.nextInt();
Level l=new Level();l.data=a;creative=false;hard=false;woodcutter=false;
if(op.equals("T")||op.equals("R")||op.equals("K")){creative=c!=0;hard=e!=0;
if(op.equals("T")){Tree t=new Tree();t.random.roll=d;t.hurt(l,0,0,b);}else if(op.equals("K")){l.depth=d;new HardRock().hurt(l,0,0,b);}else{Rock r=new Rock();r.dropCoal=d!=0;r.random.roll=f;r.hurt(l,0,0,b);}
System.out.println((l.data+" "+l.replace+" "+bit(woodcutter)+" "+String.join(" ",l.drops)).trim());}
else if(op.equals("r")||op.equals("t")||op.equals("k")){boolean ok=op.equals("k")?new HardRock().tick(l,0,0):op.equals("r")?new Rock().tick(l,0,0):new Tree().tick(l,0,0);System.out.println(bit(ok)+" "+l.data);}
else if(op.equals("H")||op.equals("L")){Mob m=new Mob();m.health=a;m.hurtTime=b;m.removed=c!=0;m.xKnockback=-3;m.yKnockback=2;Direction dir=new Direction();dir.x=e;dir.y=f;
if(op.equals("H"))m.doHurt(d,dir);else{Player.baseHealth=e;Player.extraHealth=0;m.heal(d);}System.out.println(m.health+" "+m.hurtTime+" "+m.xKnockback+" "+m.yKnockback);}
else if(op.equals("S")){Player p=new Player();p.stamina=a;if(c!=0)p.potioneffects.put(PotionType.Energy,1);boolean ok=p.payStamina(b);System.out.println(bit(ok)+" "+p.stamina);}
else if(op.equals("E")){Food item=new Food();item.count=a;item.feed=d;Player p=new Player();p.hunger=b;p.stamina=c;if(f!=0)p.potioneffects.put(PotionType.Energy,1);creative=e!=0;boolean ok=item.interactOn(new Tile(),l,0,0,p,new Direction());System.out.println(bit(ok)+" "+item.count+" "+p.hunger+" "+p.stamina);}
else throw new IllegalArgumentException(op);
}}}
}"""
    names=['HARDROCK','HTICK','TREE','ROCK','TICK','RTICK','HURT','HEAL','PAY','EAT']
    subs={k:method(*v) for k,v in zip(names,symbols.values())}
    subs['INTERACT']=method('item/StackableItem.java','protected boolean interactOn(boolean subClassSuccess)')
    return re.sub(r'\b('+'|'.join(subs)+r')\b',lambda m:subs[m[0]],head)
def run(t,stats):
    java=t/'Mech.java';java.write_text(source())
    cc=t/'native-mech';subprocess.run(['c++','-std=c++17',*source_args(),'-O2',str(H/'mechanics_driver.cpp'),'-o',cc],check=True)
    inputs=[]
    for op in 'TR':
        for a in (0,10,19,20,45,49):
            for d in (0,1,2):
                for creative in (0,1):
                    for pick in (0,1):
                        for hard in (0,1):
                            damage=1 if a%2 else 4
                            inputs.append(f'{op} {a} {damage} {creative} {d if op=="T" else pick} {hard} {d}')
    for a in (0,160,197,199):
        for b in (0,1,3,35):
            for c in (0,1):
                for d in (-3,0,1):inputs.append(f'K {a} {b} {c} {d} 0 0')
    for op in 'trk':
        for x in (0,1,4,50):inputs.append(f'{op} {x} 0 0 0 0 0')
    for op in 'HL':
        for hp in (0,3,10):
            for cooldown in (0,1,9):
                for removed in (0,1):
                    for dx,dy in [(0,1),(1,0),(0,-1),(-1,0),(0,0)]:inputs.append(f'{op} {hp} {cooldown} {removed} 5 {dx if op=="H" else 10} {dy}')
    for stamina in (0,1,5,10):
        for cost in (-2,0,1,2,20):
            for inf in (0,1):inputs.append(f'S {stamina} {cost} {inf} 0 0 0')
    for n in (0,1,4):
        for hunger in (0,8,9,10):
            for stamina in (0,1,3):
                for feed in (1,5):
                    for creative in (0,1):
                        for energy in (0,1):inputs.append(f'E {n} {hunger} {stamina} {feed} {creative} {energy}')
    serial='\n'.join(inputs)+'\n'
    gold=subprocess.check_output(['java',str(java)],input=serial,text=True).splitlines()
    native=subprocess.check_output([str(cc)],input=serial,text=True).splitlines()
    assert len(gold)==len(native)==len(inputs)
    for i,(a,b) in enumerate(zip(gold,native)):
        if a!=b:raise AssertionError(f'{inputs[i]} Java {a} != C++ {b}')
        op='mech'+inputs[i][0];stats[op]=1+stats.get(op,0)
    return len(inputs)

