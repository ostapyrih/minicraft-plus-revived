"""Check the opt-in v3 village layer on true Java terrain and seeded, controlled sparse inputs."""
import struct,subprocess,tempfile
from pathlib import Path
import sys
H=Path(__file__).resolve().parent
sys.path.insert(0,str(H.parent/'tools'))
from initial_surface_pairs import build_pinned_oracle,PIN,J
from village_oracle import build,DATA
SYMBOL='minicraft.level.Level#generateVillages()'
def run(stats=None):
    R=H.parents[1]
    sources=[J/p for p in ['level/Level.java','level/Structure.java','entity/furniture/Chest.java','item/Inventory.java','item/StackableItem.java','item/BookItem.java','item/FoodItem.java','item/TileItem.java']]+[DATA]
    for f in sources:
        rel=f.relative_to(R).as_posix()
        assert f.read_bytes()==subprocess.check_output(['git','show',PIN+':'+rel],cwd=R),rel
    with tempfile.TemporaryDirectory() as d:
        d=Path(d);cls=build_pinned_oracle(d)
        # Generate the base inputs from the genuine Java map, not the native generator.
        cases=[(s,ty,th) for s in (0,-1,1,7,987654321,2**63-1,-2**63) for ty,th in ((0,0),(1,3),(2,0),(3,2))]
        maps=subprocess.check_output(['java','-cp',cls,'minicraft.level.LevelGen'],input=''.join(f'{s} 0 0 {t} {h}\n' for s,t,h in cases).encode())
        width=48+128*128*2
        assert len(maps)==len(cases)*width
        rows=[]
        for i in range(len(cases)):
            at=i*width
            seed=struct.unpack_from('>q',maps,at+8)[0] # World.initWorld: Sky, Surface, ...
            cells=maps[at+48:at+width:2];rows.append(struct.pack('>qB',seed,0)+cells)
        # Force branch coverage that natural settings don't guarantee: no valid anchors,
        # overlapping footprint writes, max villages, edge-of-map spill and both ruin stencils.
        for seed in range(80):rows.append(struct.pack('>qB',seed,0)+bytes([0 if seed else 3])*16384)
        nWorld=len(rows)
        for seed in [*range(512),-1,-2**63,2**63-1]:
            rows.append(struct.pack('>qB',seed,1))
        data=b''.join(rows)
        java=d/'VillageOracle.java';java.write_text(build())
        subprocess.run(['java','-m','jdk.compiler/com.sun.tools.javac.Main','-d',cls,java],check=True)
        s=H.parent/'src'
        def compile_test(name):
            exe=d/name
            subprocess.run(['c++','-std=c++17','-Wall','-Wextra','-O2','-I',s,s/'domain_villages.cpp',s/'domain_village_containers.cpp',s/'domain_level_random.cpp',H/(name+'.cpp'),'-o',exe],check=True)
            return exe
        expected=subprocess.check_output(['java','-cp',cls,'VillageOracle',DATA],input=data)
        actual=subprocess.check_output([compile_test('village_driver')],input=data)
        if expected!=actual:
            off=next((i for i,(a,b) in enumerate(zip(expected,actual)) if a!=b),min(len(expected),len(actual)))
            raise AssertionError((off,len(expected),len(actual),expected[off:off+16],actual[off:off+16]))
        subprocess.run([compile_test('village_claims')],check=True)
        subprocess.run([compile_test('village_container_test')],check=True)
        k=0;houses=chests=0;natural=naturalChests=0;spills=0;houseCounts=set();shapes=set();itemKinds=set();fallbacks=0
        def bag(k):
            n=actual[k];k+=1;stacks=[]
            for _ in range(n):
                item,num=actual[k:k+2];k+=2;itemKinds.add(item);stacks.append((item,num))
            return k,stacks
        for i in range(nWorld):
            n=actual[k];k+=1;houses+=n;houseCounts.add(n)
            if i<len(cases):natural+=n
            for _ in range(n):
                x,y,t,r=actual[k:k+4];k+=4;spills+=int(x>125 or y>125);shapes.add((t,r))
            k+=144*144
            n=actual[k];k+=1;chests+=n
            if i<len(cases):naturalChests+=n
            for _ in range(n):
                k+=2;k,_=bag(k)
            k+=8
        for _ in rows[nWorld:]:
            k,res=bag(k);k+=8
            if res==[(7,2),(4,7)]:fallbacks+=1
        assert k==len(actual) and natural>0 and naturalChests>0 and 0 in houseCounts and 8 in houseCounts
        assert len(shapes)==4 and spills and len(itemKinds)==8 and fallbacks
        if stats is not None:stats['villagePlans']=nWorld
        print(f'{nWorld} finite surface fixtures, {houses} houses / {chests} chests, including {natural}/{naturalChests} on {len(cases)} genuine Java-generated starting maps. {nWorld*144**2:,} bounded & halo tile overlay bytes match; entity positions, ordered item stacks and post-call RNG match. {len(rows)-nWorld} direct village loot pairs ({fallbacks} guaranteed fallback rolls).')
        return len(rows)
if __name__=='__main__':run()
