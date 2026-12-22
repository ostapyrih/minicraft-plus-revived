"""Verbatim SaplingTile methods, same age, occupant and target. Compare return and resulting tile/data.
Audio on hurt is SDK/presentation, not an asserted native sound. Java's tile replacement resets data."""
import itertools, subprocess
from mechanics import H, method
from native_build import source_args
TICK='minicraft.level.tile.SaplingTile#tick(Level,int,int)'
HURT='minicraft.level.tile.SaplingTile#hurt(Level,int,int,Mob,int,Direction)'
def run(t,stats):
    java=t/'SaplingCases.java'
    source="""import java.util.*;class SaplingCases{
      static class Direction{} static class Mob{} static class Sound{static void play(String s){}}
      static class Level{int age,tile;boolean occupied;int getData(int x,int y){return age;}
        void setData(int x,int y,int a){age=a;}boolean isEntityOnTile(int x,int y){return occupied;}
        void setTile(int x,int y,int t){tile=t;age=0;}}
      static class Sapling{int onType=2,growsTo=1; TICK HURT }
      public static void main(String[] args){try(var r=new Scanner(System.in)){while(r.hasNextInt()){
        var s=new Sapling();var l=new Level();int op=r.nextInt();l.age=r.nextInt();l.occupied=r.nextInt()!=0;
        var ok=op==0?s.tick(l,-7,4):s.hurt(l,-7,4,new Mob(),1,new Direction());
        System.out.println((ok?1:0)+" "+l.tile+" "+l.age);}}}}"""
    for key,sig in [('TICK','public boolean tick(Level level'),('HURT','public boolean hurt(Level level')]:
        source=source.replace(key,method('level/tile/SaplingTile.java',sig))
    java.write_text(source)
    exe=t/'sapling-rule'
    subprocess.run(['c++','-std=c++17','-O2',*source_args(),H/'sapling_driver.cpp','-o',exe],check=True)
    rows=list(itertools.product(range(2), range(111), range(2)))
    data=''.join('%d %d %d\n'%r for r in rows)
    a=subprocess.check_output(['java',java],input=data,text=True).splitlines()
    b=subprocess.check_output([exe],input=data,text=True).splitlines()
    assert len(a)==len(b)==len(rows)
    for row,j,n in zip(rows,a,b):
        assert j==n,(row,j,n)
        key='saplingHurt' if row[0] else 'saplingTick'
        stats[key]=1+stats.get(key,0)
    print(f'{len(rows)} matching Java SaplingTile tick/hurt results and tile/age mutations.')
    return len(rows)
