"""Use the actual pinned rod interactions and Player.goFishing; source loot files and equal random draws."""
import itertools,json,re,subprocess
from mechanics import H,J,method
from native_build import source_args
CHANCE='minicraft.item.FishingRodItem#getChance(int,int)'
CAST='minicraft.item.FishingRodItem#interactOn(Tile,Level,int,int,Player,Direction)'
BREAK='minicraft.item.FishingRodItem#isDepleted()'
BITE='minicraft.entity.mob.Player#goFishing()'
def run(t,stats):
    java=t/'FishCases.java'
    source="""import java.util.*;class FishCases{
    static class Tile{}static class Tiles{static Tile w=new Tile();static Tile get(String name){return w;}}static class Direction{}
    static class Game{static ArrayList<String> notifications=new ArrayList<>();}
    static class Rng{long s;int calls=0,fixed=-1;int nextInt(int n){calls++;if(fixed>=0)return fixed;s=(s*1664525+1013904223)&0xffffffffL;return (int)((s>>>8)%n);}}
    static class Items{static String get(String s){return s.toLowerCase(Locale.ROOT).replace(" ","");}}
    static class AchievementsDisplay{static boolean fish;static void setAchievement(String name,boolean value){if(!name.equals("minicraft.achievement.fish"))throw new AssertionError();fish=value;}}
    static class Level{String item="-";void dropItem(int x,int y,String i){if(x!=25||y!=69||!item.equals("-"))throw new AssertionError();item=i;}}
    static class Player{int x=25,y=69,fishingLevel,fishingTicks=120,maxFishingTicks=120;boolean isFishing,swimming;boolean isSwimming(){return swimming;}
    Rng random=new Rng();Level level=new Level();BITE}
    static class FishingData{TABLES}
    static class FishingRodItem{int uses,level;Rng random=new Rng();THRESHOLD GET CAST DEPLETED}
    public static void main(String[] args){try(var r=new Scanner(System.in)){while(r.hasNext()){
    var op=r.next();var rod=new FishingRodItem();var p=new Player();rod.level=r.nextInt();Game.notifications.clear();AchievementsDisplay.fish=false;
    if(op.equals("C")){System.out.println(rod.getChance(r.nextInt(),rod.level));}
    else if(op.equals("I")){p.fishingLevel=r.nextInt();rod.uses=r.nextInt();p.isFishing=r.nextInt()!=0;p.fishingTicks=r.nextInt();
    boolean water=r.nextInt()!=0;p.swimming=r.nextInt()!=0;boolean out=rod.interactOn(water?Tiles.w:new Tile(),p.level,0,0,p,null);
    System.out.println((out?1:0)+" "+rod.uses+" "+(p.isFishing?1:0)+" "+p.fishingLevel+" "+p.fishingTicks);}
    else if(op.equals("D")){rod.uses=r.nextInt();rod.random.fixed=r.nextInt();boolean out=rod.isDepleted();
    System.out.println((out?1:0)+" "+(Game.notifications.equals(List.of("Your Fishing rod broke."))?1:0));}
    else{p.fishingLevel=rod.level;p.isFishing=true;p.fishingTicks=0;p.random.s=r.nextLong();p.goFishing();
    System.out.println((p.isFishing?1:0)+" "+p.fishingTicks+" "+p.level.item+" "+(Game.notifications.contains("Fishnorris got away")?1:0)+" "+(AchievementsDisplay.fish?1:0)+" "+p.random.calls);}
    }}}}"""
    rod=(J/'item/FishingRodItem.java').read_text();threshold=rod[rod.index('private static final int[][] LEVEL_CHANCES'):].split('};',1)[0]+'};'
    data=H.parents[1]/'src/client/resources/resources/data/fishing'
    tables=''.join('static List<String> '+n+'Data=List.of('+','.join(map(json.dumps,(data/(n+'_loot.txt')).read_text().splitlines()))+');' for n in ('fish','tool','junk','rare'))
    source=source.replace('THRESHOLD',threshold).replace('TABLES',tables)
    for symbol,file,sig in [('BITE','entity/mob/Player.java','private void goFishing()'),('GET','item/FishingRodItem.java','public static int getChance(int idx, int level)'),('CAST','item/FishingRodItem.java','public boolean interactOn(Tile tile, Level level, int xt, int yt, Player player, Direction attackDir)'),('DEPLETED','item/FishingRodItem.java','public boolean isDepleted()')]:source=source.replace(symbol,method(file,sig))
    java.write_text(source)
    rows=['C %d %d'%r for r in itertools.product(range(4),repeat=2)]
    rows+=['I '+' '.join(map(str,r)) for r in itertools.product(range(4),(0,3),(0,34),(0,1),(4,120),(0,1),(0,1))]
    rows+=['D %d %d %d'%(tier,n,k) for tier in range(4) for n in (0,20,21,22,30,119,120,121,139) for k in (0,1,80,98,99)]
    rows+=['F %d %d'%(tier,seed) for tier in range(4) for seed in range(2048)]
    exe=t/'fishing';subprocess.run(['c++','-std=c++17','-O2',*source_args(),H/'fishing_driver.cpp','-o',exe],check=True)
    inputs='\n'.join(rows)+'\n';a=subprocess.check_output(['java',java],input=inputs,text=True).splitlines();b=subprocess.check_output([exe],input=inputs,text=True).splitlines()
    assert len(a)==len(b)==len(rows)
    loot=set()
    for row,j,n in zip(rows,a,b):
        assert j==n,(row,j,n)
        if row[0]=='F':loot.add(j.split()[2])
    expected={s.replace(' ','') for f in data.glob('*_loot.txt') for line in f.read_text().splitlines() for s in line.split(':',1)[1].split(',') if not s.startswith(';')}
    assert expected<=loot,expected-loot
    for op,k in [('C','rodChance'),('I','castRod'),('D','breakRod')]:stats[k]=sum(row[0]==op for row in rows)
    print(f'{len(loot)-1} catchable entries observed. Actual Player.goFishing rolls and state compared, no claim of external achievement delivery.')
    return len(rows)
