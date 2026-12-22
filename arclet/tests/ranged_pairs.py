"""Call the untouched pinned Mob / ObsidianKnight damage filters. Compare result AND attacker's removal flag."""
import itertools,subprocess
from native_build import source_args
from mechanics import H,method
MOB='minicraft.entity.mob.Mob#calculateEntityDamage(Entity,int)'
KNIGHT='minicraft.entity.mob.ObsidianKnight#calculateEntityDamage(Entity,int)'
def run(t,stats):
    java=t/'ImpactCases.java'
    source="""import java.util.*;class ImpactCases{
static class Entity{boolean removed;void remove(){removed=true;}} static class Arrow extends Entity{}
static class Mob{BASE}static class ObsidianKnight extends Mob{int phase;KNIGHT}
public static void main(String[] args){try(var r=new Scanner(System.in)){while(r.hasNext()){
int isKnight=r.nextInt(),isArrow=r.nextInt(),phase=r.nextInt(),damage=r.nextInt(),removed=r.nextInt();
var k=new ObsidianKnight();k.phase=phase;Mob target=isKnight!=0?k:new Mob();
Entity attacker=isArrow!=0?new Arrow():new Entity();attacker.removed=removed!=0;
int out=target.calculateEntityDamage(attacker,damage);
System.out.println(out+" "+(attacker.removed?1:0));
}}}}"""
    signature='public int calculateEntityDamage(Entity attacker, int damage)'
    java.write_text(source.replace('BASE',method('entity/mob/Mob.java',signature)).replace('KNIGHT',method('entity/mob/ObsidianKnight.java',signature)))
    exe=t/'impact-filter';subprocess.run(['c++','-std=c++17','-O2',*source_args(),H/'ranged_driver.cpp','-o',exe],check=True)
    rows=list(itertools.product((0,1),(0,1),(0,1),(-1,0,1,3,7,18,2500),(0,1)))
    data=''.join(' '.join(map(str,row))+'\n' for row in rows)
    ja=subprocess.check_output(['java',java],input=data,text=True).splitlines()
    na=subprocess.check_output([exe],input=data,text=True).splitlines()
    assert len(ja)==len(na)==len(rows)
    for row,j,n in zip(rows,ja,na):assert j==n,(row,j,n)
    for k,i in [('mobEntityDamage',0),('knightEntityDamage',1)]:stats[k]=sum(row[0]==i for row in rows)
    return len(rows)
