"""Verbatim FarmTile/CropTile methods. Compare final tile, data, return, and every RNG bound."""
from mechanics import H,method
from native_build import source_args
import itertools,subprocess
pairs={
  'F':('minicraft.level.tile.farming.FarmTile#tick(Level,int,int)','play::plainFieldTick','FarmTile','public boolean tick(Level level, int xt, int yt)'),
  'C':('minicraft.level.tile.farming.CropTile#tick(Level,int,int)','play::cropTick','CropTile','public boolean tick(Level level, int xt, int yt)'),
  'N':('minicraft.level.tile.farming.CropTile#getFertilization(int)','play::fertilization','CropTile','public int getFertilization(int data)')}
def run(t,stats):
    java=t/'FarmCases.java';code='''import java.util.*;class FarmCases{
static class Tile{}static class WaterTile extends Tile{}static class Tiles{static Tile get(String s){return new Tile();}}
static class Rng {int a,b,used;StringBuilder log=new StringBuilder();int nextInt(int n){log.append(" "+n);return (used++==0?a:b)%n;}}
static class FarmTile extends Tile{Rng random=new Rng(); RULE_F}
static class CropTile extends FarmTile{int maxAge=7; RULE_C RULE_N}
static class Level{int data,fields,moist,same;boolean wet,dirt;CropTile crop;
int bit(int x,int y){int n=(x+1)+(y+1)*3;return 1<<(n<4?n:n-1);}
Tile[] getAreaTiles(int x,int y,int r){if(r!=4)throw new AssertionError(r);return new Tile[]{wet?new WaterTile():new Tile()};}
Tile getTile(int x,int y){if(x==0&&y==0)return crop;int m=bit(x,y);return (same&m)!=0?crop:(fields&m)!=0?new FarmTile():new Tile();}
int getData(int x,int y){return x==0&&y==0?data:(moist&bit(x,y))!=0?7:0;}
void setData(int x,int y,int n){if(x!=0||y!=0)throw new AssertionError();data=n;}
void setTile(int x,int y,Tile t){dirt=true;data=0;}}
public static void main(String[] args){try(var sc=new Scanner(System.in)){while(sc.hasNext()){
String op=sc.next();var l=new Level();l.data=sc.nextInt();l.wet=sc.nextInt()!=0;l.fields=sc.nextInt();l.moist=sc.nextInt();l.same=sc.nextInt();
var c=new CropTile();l.crop=c;FarmTile f=op.equals("F")?new FarmTile():c;f.random.a=sc.nextInt();f.random.b=sc.nextInt();
boolean changed=false;if(op.equals("N"))l.data=c.getFertilization(l.data);else changed=f.tick(l,0,0);
System.out.println(l.data+" "+(l.dirt?1:0)+" "+(changed?1:0)+f.random.log);
}}}}'''
    for k,(_,_,clazz,sig) in pairs.items():
        code=code.replace('RULE_'+k,method('level/tile/farming/'+clazz+'.java',sig))
    java.write_text(code);exe=t/'farm'
    subprocess.run(['c++','-std=c++17','-O2',*source_args(),H/'farm_driver.cpp','-o',exe],check=True)
    rows=[]
    def add(*vs):rows.append(' '.join(map(str,vs)))
    for wet,m,r in itertools.product((0,1),(0,1,7),(0,5)):add('F',m,wet,0,0,0,r,3)
    for n in (0,1,63,128,255,65535):add('N',n,0,0,0,0,0,0)
    for wet,m,stage,fert,mask,r0,r1 in itertools.product((0,1),(0,7),(0,5,7),(0,30,510),(0,0x1a,0x5a,0xa5,0xff),(0,7),(0,15)):
        add('C',(fert<<7)+(stage<<3)+m,wet,mask|(8 if mask else 0),mask&0x55,mask,r0,r1)
    data='\n'.join(rows)+'\n';a=subprocess.check_output(['java',java],input=data,text=True).splitlines()
    b=subprocess.check_output([exe],input=data,text=True).splitlines();assert len(a)==len(b)==len(rows)
    for row,g,n in zip(rows,a,b):
        assert g==n,(row,g,n)
        tag='farm'+row[0];stats[tag]=stats.get(tag,0)+1
    return len(rows)
