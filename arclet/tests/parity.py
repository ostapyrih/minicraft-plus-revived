from native_build import source_args, shared_objects
"""Run one typed corpus through real upstream Java and native rules, then derive coverage."""
from pathlib import Path
import tempfile,sys,subprocess,re,shutil,math,json,random
HERE=Path(__file__).resolve().parent
sys.path.insert(0,str(HERE.parent/'tools'))
from rules import ITEMS,BIOMES,J,ident
import acceptance, movement_pairs
import recovery_pairs
import village_pairs
import sapling_pairs,lantern_pairs,creeper_pairs,slime_pairs,natural_stairs_pairs,construction_pairs
import expansion_pairs,initial_surface_pairs
import potato_pairs,landscape_pairs,sleep_pairs,fishing_pairs,skeleton_pairs,daylight_pairs,ranged_pairs,summon_pairs,sheep_pairs,heart_pairs,armor_pairs,knight_pairs,farm_pairs,wizard_pairs,mechanics,ore_tools,level_pairs,food_pairs,chest_pairs
def check(cmd,**opts):return subprocess.check_output(cmd,text=True,**opts)
def compile_java(files,classes):check(['java','-m','jdk.compiler/com.sun.tools.javac.Main','-d',str(classes),*map(str,files)])
def pairs():
    simple={'minicraft.util.Simplex#noise3(double,double,double)':('world::Noise::sample','noise'),
          'minicraft.item.Recipe#checkCanCraft(Player)':('play::craftable','can'),
          'minicraft.item.Recipe#craft(Player)':('play::craft','craft')}
    for tag,(symbol,native) in construction_pairs.pairs.items():simple[symbol]=(native,tag)
    simple[expansion_pairs.SYMBOL]=("world::expansion::closest","closestBiome")
    simple[initial_surface_pairs.SYMBOL]=('world::initial::surface','initialSurface')
    simple[initial_surface_pairs.SKY]=("world::initial::ExtremeRegion::skyChunk","initialSky")
    simple[initial_surface_pairs.DUNGEON]=("world::initial::ExtremeRegion::dungeonChunk","initialDungeon")
    simple[initial_surface_pairs.CAVES]=("world::initial::CaveRegion::generateChunk","initialCaves")
    for k,i in [('Temperature',0),('Height',1),('Humidity',2)]:
        simple[f'minicraft.level.noise.LevelNoise#get{k}(int,int)']=('world::climate',f'cl{i}')
    for b in BIOMES:
        simple[f'minicraft.level.biome.{b}Biome#generate(ChunkManager,int,int)']=('world::biomeCell','tile'+b)
        weight=b+'Biome' if b in ('Ocean','Rock','River','RiverBank') else 'Biome'
        simple[f'minicraft.level.biome.{weight}#getGenerationWeight(LevelNoise,int,int)']=('world::weight','w'+weight)
    for op,symbol,native in [
        ('K','level.tile.HardRockTile#hurt(Level,int,int,int)','rules::hardRockHurt'),('k','level.tile.HardRockTile#tick(Level,int,int)','rules::recover'),
        ('T','level.tile.TreeTile#hurt(Level,int,int,int)','rules::treeHurt'),('R','level.tile.RockTile#hurt(Level,int,int,int)','rules::rockHurt'),
        ('t','level.tile.TreeTile#tick(Level,int,int)','rules::recover'),('r','level.tile.RockTile#tick(Level,int,int)','rules::recover'),
        ('H','entity.mob.Mob#doHurt(int,Direction)','rules::doHurt'),('L','entity.mob.Mob#heal(int)','rules::heal'),
        ('S','entity.mob.Player#payStamina(int)','rules::payStamina'),
        ('E','item.FoodItem#interactOn(Tile,Level,int,int,Player,Direction)','rules::eat')]:
        simple['minicraft.'+symbol]=(native,'mech'+op)
    for key,(sym,native,*_) in ore_tools.pairs.items():simple[sym]=(native,"tool"+key)
    for key,(sym,native,*_) in level_pairs.pairs.items():simple[sym]=(native,"level"+key)
    simple[food_pairs.SYMBOL]=("play::rollMobDrops","foodDrops")
    simple[chest_pairs.SYMBOL]=("play::countInChest","chestCount")
    simple[wizard_pairs.SYMBOL]=("play::bossHurt","wizardHurt")
    simple[landscape_pairs.WATER]=('play::flowTick','waterFlow')
    simple[landscape_pairs.LAVA]=('play::flowTick','lavaFlow')
    simple[landscape_pairs.BUCKET]=('play::bucketFor','bucketFill')
    simple[fishing_pairs.CHANCE]=('play::fishing::threshold','rodChance')
    simple[fishing_pairs.CAST]=('play::fishing::cast','castRod')
    simple[fishing_pairs.BREAK]=('play::fishing::broken','breakRod')
    simple[daylight_pairs.SYMBOL]=('play::setDayTime','dayphase')
    simple[heart_pairs.SYMBOL]=('play::useHeart','heartUse')
    simple[armor_pairs.SYMBOL]=('play::equipArmor','armorEquip')
    simple[knight_pairs.SYMBOL]=('play::touchStatue','knightStatue')
    simple[wizard_pairs.KNIGHT]=('play::bossHurt','knightHurt')
    for k,(symbol,native,*_) in farm_pairs.pairs.items():simple[symbol]=(native,"farm"+k)
    simple[ranged_pairs.MOB]=("play::mobEntityDamage","mobEntityDamage")
    simple[ranged_pairs.KNIGHT]=("play::knightEntityDamage","knightEntityDamage")
    simple[sleep_pairs.SYMBOL]=("play::bedPermission","bedPermission")
    simple[slime_pairs.SLIME]=("play::randomizeSlime","slimeS")
    simple[slime_pairs.BASE]=("play::randomWalk","slimeM")
    simple[sapling_pairs.TICK]=("play::tickSapling","saplingTick")
    simple[sapling_pairs.HURT]=("play::hurtSapling","saplingHurt")
    return simple
def read_recs():
    s=(J/'item/Recipes.java').read_text();ret={};seen={};stations={}
    for shelf,token in re.findall(r'(\w+)Recipes\.add\(new Recipe\(([^;]+)\)\);',s):
        if shelf not in ('craft','workbench','anvil','furnace','oven','loom','enchant','dyeVat'):continue
        kv=re.findall(r'"([^"_]+)_(\d+)"',token)
        assert kv and all(ident(k) in ITEMS for k,_ in kv)
        name=ident(kv[0][0])
        seen[name]=seen.get(name,0)+1
        key=name if seen[name]==1 else name+'#'+str(seen[name])
        ret[key]=kv
        stations[key]=('craft','workbench','furnace','anvil','oven','loom','enchant','dyeVat').index(shelf)
    order=(HERE.parent/"tools/recipe_ids.txt").read_text().split()
    assert len(ret)==195 and set(order)==set(ret)
    header=(HERE.parent/'src/generated/recipes.h').read_text()
    rows=re.findall(r'\{(I\w+,\d+,I\w+,\d+,I\w+,\d+,\d+,I\w+,\d+,I\w+,\d+)\}',header)
    assert len(rows)==len(order)==195
    for key,row in zip(order,rows):
        fields=row.split(',')
        assert int(fields.pop(6))==stations[key],key
        pairs=[(i[1:],int(n)) for i,n in zip(fields[::2],fields[1::2]) if int(n)]
        assert pairs==[(ident(i),int(n)) for i,n in ret[key]],key
    return [ret[k] for k in order]
def build_oracle(t):
    pkg=t/'src';classes=t/'classes';classes.mkdir();files=[]
    def src(path,s):
        f=pkg/path;f.parent.mkdir(parents=True,exist_ok=True);f.write_text(s);files.append(f)
    # Only boundaries are replaced: clock, tile store, inventory, game mode, secondary effects.
    # Compile the real, unmodified implementations as source, not a second model of the rules.
    for p in ['util/Simplex.java','level/noise/LevelNoise.java','level/biome/Biome.java','item/Recipe.java']+[f'level/biome/{b}Biome.java' for b in BIOMES]:files.append(J/p)
    src('minicraft/level/biome/FixedClock.java','package minicraft.level.biome; public class FixedClock{public static void set(long x){System.t=x;}} class System{static long t;static long nanoTime(){return t;}}')
    src('minicraft/level/tile/Tiles.java','package minicraft.level.tile;public class Tiles{public static String get(String s){return s;}}')
    src('minicraft/level/ChunkManager.java','package minicraft.level;import minicraft.level.noise.LevelNoise;public class ChunkManager{public String tile="";public int data,decor;LevelNoise n;public ChunkManager(LevelNoise n){this.n=n;}public LevelNoise getTileNoise(int x,int y){return n;}public void setTile(int x,int y,String tile,int data){this.tile=tile;this.data=data;}}')
    src('minicraft/level/Structure.java','package minicraft.level;public class Structure{public static final Structure ornateLavaPool=new Structure(); public void draw(ChunkManager map,int x,int y){map.decor++;}}')
    src('minicraft/core/Game.java','package minicraft.core;public class Game{public static boolean isMode(String s){return false;}}')
    src('minicraft/item/Item.java','package minicraft.item;public class Item{public String id;public Item(String s){id=s.toLowerCase(java.util.Locale.ROOT).replace(" ","");}}')
    src('minicraft/item/Items.java','package minicraft.item;public class Items{public static Item get(String s){return new Item(s);}}')
    src('minicraft/entity/mob/Player.java',"""package minicraft.entity.mob;import minicraft.item.Item;import java.util.*;
public class Player{public int x,y;public Bag inv=new Bag();public Bag getInventory(){return inv;}
public Floor getLevel(){return new Floor();}public static class Floor{public void dropItem(int x,int y,Item i){throw new AssertionError("unexpected overflow");}}
public static class Bag{public Map<String,Integer> values=new HashMap<>();public int count(Item i){return values.getOrDefault(i.id,0);}public void removeItems(Item i,int n){values.put(i.id,count(i)-n);}public Item add(Item i){values.put(i.id,count(i)+1);return null;}}}""")
    compile_java(files+[HERE/'Oracle.java'],classes);return classes
def inventory():
    symbols=check(['java',str(HERE/'Inventory.java'),str(J)]).splitlines()
    from scope import classify
    return [(s,*classify(s)) for s in symbols]
def cov(inventory, counts,write=False):
    excluded=[(s,k,r) for s,k,r in inventory if k!="game"]
    excl=HERE/"parity-excluded.tsv"
    txt="upstream_Symbol\tclassification\treason\n"+"".join("\t".join(v)+"\n" for v in excluded)
    if write:excl.write_text(txt)
    elif excl.read_text()!=txt:raise AssertionError("Exclusion inventory drift; explicitly review new, removed or reclassified entries.")
    inventory=[s for s,k,_ in inventory if k=="game"]
    mappings=pairs();source=set(inventory)
    if set(mappings)-source:raise ValueError(f'No such pinned Java symbol: {set(mappings)-source}')
    # Maintain useful distinctions inside a deliberately conservative denominator.
    records=[]
    for symbol in inventory:
        native,test=mappings.get(symbol,('',''))
        state='paired' if test else 'missing'
        if not test and symbol=='minicraft.level.Level#isLight(int,int)':native='play::placedLampsLight';state='partial: narrow-phase compared; intentionally tile-indexed candidates instead of mixed-unit desktop rectangle'
        if not test and symbol.startswith('minicraft.entity.mob.Creeper#'):
            for name,fn,reason in [('tick()','tickFuse','clock, damage and tile requests; inherited movement/ticker differ'),('die()','creeperLoot','item and RNG outputs; parent score/ground pickups not ported'),('touchedBy(Entity)','touchCreeper','timing and player hurt; game reports fuse state visually, without Java sound backend')]:
                if symbol.endswith('#'+name):native='play::'+fn;state='partial: '+reason
        if not test and symbol=='minicraft.entity.mob.Slime#tick()':native='play::advanceHop';state='partial: jump clock/stopping paired; inherited pixel movement and AI omitted'
        if not test and symbol=='minicraft.entity.mob.Slime#die()':native='play::slimeDrops';state='partial: difficulty/score loot roll paired; parent rewards and drop entities missing'
        if not test and symbol==potato_pairs.ZOMBIE:native='play::zombieDrops';state='partial: all difficulty drops and RNG paired; pickup entities, inherited score/death not paired'
        if not test and symbol==potato_pairs.CROP:native='play::cropYield';state='partial: drops, score request and soil moisture paired; score mode, pickup entities and sound not ported'
        if not test and symbol==village_pairs.SYMBOL:native='world::village::generate';state='partial: 128x128 initial village structures, chests and RNG paired; v3 only, other world sizes unpaired'
        if not test and symbol=='minicraft.entity.furniture.Chest#populateInvRandom(Random,String,int)':native='world::village::roll';state='partial: ordered villagehouse loot on empty chests paired; other tables and prefilled inventories unpaired'
        if not test and symbol==fishing_pairs.BITE:native='play::fishing::reel';state='partial: loot, line, notice and fish event compared; SDK achievement delivery not ported'
        if not test and symbol==summon_pairs.SYMBOL:native='play::summonKnightStatue';state='partial: normal-mode obsidian poppet and air totem paired'
        if not test and symbol=='minicraft.entity.mob.Skeleton#tick()':native='play::skeletonClock';state='partial: eligible timer and spawn boundary paired; inherited AI not paired'
        if not test and symbol=='minicraft.entity.mob.Skeleton#die()':native='play::skeletonDrops';state='partial: all difficulty loot rolls paired; inherited death/score not paired'
        if not test and symbol==sheep_pairs.SYMBOL:native='play::shearWhiteSheep';state='partial: 192 tool and 32 dye cases compared to Java; world drop timing still separate'
        if not test and symbol=='minicraft.entity.mob.Player#doHurt(int,Direction)':state='partial: armor damage/breakage; desktop mode, knockback and presentation not paired'
        if not test and symbol.startswith('minicraft.level.LevelGen#advanceChunk'):native='world::expansion::sample';state='partial: all raw cell/biome/data and structure emissions paired under controlled time; not the Java staging or resolved map'
        if not test and symbol.startswith('minicraft.saveload.'):state='unpaired semantic persistence; native format is not parity evidence'
        if not test and symbol.startswith(('minicraft.entity.mob.Mob#move(', 'minicraft.entity.Entity#move(', 'minicraft.entity.Entity#moveX(', 'minicraft.entity.Entity#moveY(')):
            native='play::Game::walk'
            state='blocked: movement_pairs.py exercises the movement chain only, individual methods unverified'
        if not test and symbol.startswith(('minicraft.level.tile.TreeTile#hurt','minicraft.level.tile.RockTile#hurt')):state='partial: harvest and drops; no function pair'
        if not test and symbol=='minicraft.level.Level#loadChunk(int,int)':native='world::stairs::landing';state='partial: local arrival map compared; reverse edits, full stage lifecycle and boss-room side effects not equivalent'
        if not test and symbol=='minicraft.entity.furniture.DeathChest#touchedBy(Entity)':native='play::recovery::reclaim';state='partial: available-capacity recovery matches; bounded stacks, equipped armor and expiry differ'
        records.append((symbol,native or '-',test or '-',state))
    pin=HERE/'parity-inventory.tsv'
    table='upstream_Symbol\tnative\tfixture\tstatus\n'+''.join('\t'.join(r)+'\n' for r in records)
    if write:pin.write_text(table);return
    if pin.read_text()!=table:raise AssertionError('Inventory drift: inspect then explicitly regenerate --inventory.')
    missing=[test for _,test in mappings.values() if not counts.get(test)]
    if missing:raise AssertionError(f'Expected pairs not executed: {missing}')
    print(f"{sum(k=='sdk' for _,k,_ in excluded)} SDK-replaced; {sum(k=='outside' for _,k,_ in excluded)} outside single-player/client scope. Neither counts toward parity.")
    print(f'{len(mappings)}/{len(inventory)} declarations have registered fixtures. See parity-inventory.tsv.')
    return records
def main():
    if not __debug__:
        raise SystemExit('Parity requires Python assertions enabled')
    if sys.argv[1:] not in ([], ['--inventory'], ['--movement']):
        raise SystemExit('Usage: parity.py [--movement | --inventory]')
    acceptance.verify_source(J)
    if sys.argv[1:] == ['--movement']:
        return int(bool(movement_pairs.run()))
    inv=inventory()
    if sys.argv[1:]==['--inventory']:return cov(inv,{},True)
    with shared_objects():
        return compare(inv)


def compare(inv):
    movement = movement_pairs.run()
    differences = {}
    def exact(label, left, right, i):
        if float(left).hex() != float(right).hex():
            if label not in differences:
                print(f'{label}: {inputs[i]} Java={left} Arclet={right}', flush=True)
            differences[label] = differences.get(label, 0) + 1
        counts[label] = counts.get(label, 0) + 1

    recs=read_recs();inputs=[];info=[]
    rng=random.Random(236)
    for b,name in enumerate(BIOMES):
        for x,y,seed,clock in [(0,0,0,0),(-64,-1,256,1),(63,64,256,5),(1003,-201,1234567,42)]+[(rng.randrange(-512,513),rng.randrange(-512,513),rng.randrange(65536),rng.randrange(1<<24)) for _ in range(72)]:
            inputs.append(f'G {seed} {x} {y} {b} {clock}');info.append(('G',name))
    # Fixed Java Random seeds trigger the rare ornate pool draw and second-roll stair separately.
    for clock in (5184,1157):
        for x in range(-8,9):
            b=BIOMES.index("Dungeon");inputs.append(f'G 256 {x} 3 {b} {clock}');info.append(('G','Dungeon'))
    for idx,kv in enumerate(recs):
        cost={ident(k):int(n) for k,n in kv[1:]}
        for v in [0,-1,1,2]:  # no stock, one short, exact budget and surplus
            stock={k:(0 if v==0 else max(0,n-1) if v==-1 else n*v) for k,n in cost.items()}
            inputs.append('C '+str(idx)+' '+' '.join(str(stock.get(k,0)) for k in ITEMS));info.append(('C',idx))
        # Independently remove each input: the cheaper two-input recipes must not accidentally
        # accept or charge part of a three-/four-input workstation recipe.
        if len(cost)>2:
            for missing in cost:
                stock=dict(cost);stock[missing]-=1
                inputs.append('C '+str(idx)+' '+' '.join(str(stock.get(k,0)) for k in ITEMS));info.append(('C',idx))
    with tempfile.TemporaryDirectory() as tmp:
        t=Path(tmp);classes=build_oracle(t);exe=t/'native'
        check(['c++','-std=c++17',*source_args(),'-O2','-ffp-contract=off',str(HERE/'parity_driver.cpp'),'-o',str(exe)])
        serialized='\n'.join(inputs)+'\n'
        j=check(['java','-cp',str(classes),'Oracle',','.join(ITEMS),*[';'.join(k+'_'+q for k,q in r) for r in recs]],input=serialized).splitlines()
        n=check([str(exe)],input=serialized).splitlines()
    assert len(inputs)==len(j)==len(n)
    counts={}
    def eq(label,cond,i):
        if not cond: raise AssertionError(f'{label}: {inputs[i]}\n Java {j[i]}\n  C++ {n[i]}')
        counts[label]=counts.get(label,0)+1
    dungeon_events=set()
    for i,(op,k) in enumerate(info):
        a,b=j[i].split(),n[i].split()
        if op=='C':
            eq('can',a[0]==b[0],i);eq('craft',a[1:]==b[1:],i)
        else:
            assert len(a)==len(b)==8
            exact('noise',a[0],b[0],i)
            for l in range(3):exact('cl'+str(l),a[l+1],b[l+1],i)
            exact('w'+(k+'Biome' if k in ('River','RiverBank','Ocean','Rock') else 'Biome'),a[4],b[4],i)
            eq('tile'+k,a[5:]==b[5:],i)
            if k=='Dungeon':dungeon_events.add((a[5],a[7]))
    assert any(draw=='1' for _,draw in dungeon_events) and ('6','0') in dungeon_events
    with tempfile.TemporaryDirectory() as tmp:extra=mechanics.run(Path(tmp),counts)+ore_tools.run(Path(tmp),counts)+level_pairs.run(Path(tmp),counts)+food_pairs.run(Path(tmp),counts)+chest_pairs.run(Path(tmp),counts)+wizard_pairs.run(Path(tmp),counts)+farm_pairs.run(Path(tmp),counts)+wizard_pairs.run(Path(tmp),counts,'ObsidianKnight')+knight_pairs.run(Path(tmp),counts)+armor_pairs.run(Path(tmp),counts)+heart_pairs.run(Path(tmp),counts)+sheep_pairs.run(Path(tmp),counts)+summon_pairs.run(Path(tmp),counts)+ranged_pairs.run(Path(tmp),counts)+daylight_pairs.run(Path(tmp),counts)+skeleton_pairs.run(Path(tmp),counts)+sleep_pairs.run(Path(tmp),counts)+fishing_pairs.run(Path(tmp),counts)+potato_pairs.run(Path(tmp),counts)+landscape_pairs.run(Path(tmp),counts)
    with tempfile.TemporaryDirectory() as tmp:extra+=construction_pairs.run(Path(tmp),counts)+slime_pairs.run(Path(tmp),counts)+creeper_pairs.run(Path(tmp),counts)+lantern_pairs.run(Path(tmp),counts)+sapling_pairs.run(Path(tmp),counts)
    extra+=initial_surface_pairs.run(counts)+expansion_pairs.run(counts)+natural_stairs_pairs.run()+village_pairs.run()
    with tempfile.TemporaryDirectory() as tmp:extra+=recovery_pairs.run(Path(tmp),counts)
    print(f'{len(inputs)+extra} other Java/native comparisons executed.')
    records = cov(inv,counts)
    reasons = acceptance.blockers(records, counts, movement, differences)
    if differences:
        print('Exact numeric differences by fixture:', differences)
    if reasons or differences:
        print('ACCEPTANCE BLOCKED', dict(reasons))
        return 1
    print('All registered gameplay comparisons passed with complete inventory coverage.')
    return 0


if __name__=='__main__':sys.exit(main())
