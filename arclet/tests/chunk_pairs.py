"""Partial Java references for storage addressing and sleeping mob timers."""
from pathlib import Path
import subprocess, tempfile
from native_build import source_args

here = Path(__file__).resolve().parent
java = here.parents[1] / 'src/client/java/minicraft'
def statement(file, prefix):
    lines = (java/file).read_text().splitlines()
    return next(s.strip().split('//')[0] for s in lines if s.strip().startswith(prefix))

manager = 'level/ChunkManager.java'
program = '''import java.util.Scanner;
class ChunkReference {
    SIZE
    public static void main(String[] args) {
        Scanner input = new Scanner(System.in);
        while(input.hasNextInt()) {
            int tileX=input.nextInt(),tileY=input.nextInt(),hurtTime=input.nextInt();
            int ticks=input.nextInt(), x=tileX,y=tileY;
            ADDRESS
            INDEX
            for(int i=0;i<ticks;i++){HURT}
            System.out.println(cX+" "+cY+" "+index+" "+hurtTime);
        }
    }
}'''.replace('SIZE',statement(manager,'public static final int CHUNK_SIZE')) \
    .replace('ADDRESS',statement(manager,'int cX = Math.floorDiv(tileX')) \
    .replace('INDEX',statement(manager,'int index = Math.floorMod(tileX')) \
    .replace('HURT',statement('entity/mob/Mob.java','if (hurtTime > 0) hurtTime--;'))
coords = (-32000,-129,-128,-65,-64,-63,-1,0,1,63,64,65,127,128,32000)
cases = [f'{x} {y} {h} {n}' for x in coords for y in coords for h in (0,1,10) for n in (0,1,4,10,600)]
data = '\n'.join(cases)+'\n'
with tempfile.TemporaryDirectory() as work:
    root = Path(work)
    ref = root/'ChunkReference.java'
    ref.write_text(program)
    expected = subprocess.check_output(['java',ref],input=data,text=True).splitlines()
    driver = root/'chunk.cpp'
    driver.write_text('''#include "domain/game.h"
#include <iostream>
using namespace play;
int main(){
    int x,y,h,n;
    while(std::cin>>x>>y>>h>>n){
        ChunkAddress key(x,y);
        Mob m{};
        m.hurtTime=h;
        advanceDistant(m,n);
        std::cout<<key.x<<" "<<key.y<<" "<<key.index<<" "<<int(m.hurtTime)<<std::endl;
    }
}''')
    exe=root/'chunks'
    subprocess.run(['c++','-std=c++17','-O1',*source_args(),driver,'-o',exe],check=True)
    actual=subprocess.check_output([exe],input=data,text=True).splitlines()
    assert len(actual)==len(expected)==len(cases)
    for row,a,b in zip(cases,expected,actual):
        assert a==b,(row,a,b)
    print('PASS',len(cases),'Java chunk address, local index and hurt timer comparisons')
