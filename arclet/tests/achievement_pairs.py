"""Run the pinned CraftingDisplay reward branch against every Arclet recipe."""
import json,re,subprocess,tempfile
from pathlib import Path
from native_build import source_args

root=Path(__file__).resolve().parents[1]
src=(root.parent/'src/client/java/minicraft/screen/CraftingDisplay.java').read_text()
start=src.index('if (selectedRecipe.getProduct().equals(')
branch=src[start:src.index('selectedRecipe.craft(player);',start)]
java='''import java.util.*;
class Awards {
    static String result;
    static class Items {
        static String get(String s) {return s.toLowerCase(Locale.ROOT).replace(" ","");}
    }
    static class AchievementsDisplay {
        static void setAchievement(String key,boolean earned) {
            if (!earned || !result.equals("-")) throw new AssertionError();
            result=key.substring(key.lastIndexOf('.')+1);
        }
    }
    record Product(String name) {String getProduct(){return name;}}
    public static void main(String[] args) {
        Scanner input=new Scanner(System.in);
        while(input.hasNext()) {
            Product selectedRecipe=new Product(input.next());
            result="-";
            if(input.nextInt()!=0) {BRANCH}
            System.out.println(result);
        }
    }
}'''.replace('BRANCH',branch)
ids=[a['id'] for a in json.loads((root/'game.json').read_text())['achievements']]
native=(root/'src/native_runtime.cpp').read_text().split('entries[] = {')[1].split('};')[0]
assert re.findall(r'\ba_(\w+)',native)==ids
with tempfile.TemporaryDirectory() as work:
    d=Path(work)
    ref=d/'Awards.java'
    ref.write_text(java)
    driver=d/'awards.cpp'
    driver.write_text('''#include "domain/game.h"
#include <cassert>
#include <cstdio>
using namespace play;
int main() {
    Tile stations[]={grass,workbench,furnacestation,anvilstation,ovenstation,loomstation,enchanterstation};
    for (int i=0;i<NR;i++) for (int stocked=0;stocked<2;stocked++) {
        Game g;
        g.start(256);
        assert(set(g.s,1,0,Surface,stations[recipes[i].station]));
        if(stocked)for(auto &n:g.s.items)n=999;
        assert(g.make(i)==bool(stocked));
        printf("%s %d %u\\n",names[recipes[i].out],stocked,unsigned(g.earned[0]));
    }
}''')
    exe=d/'awards'
    subprocess.run(['c++','-std=c++17','-O1',*source_args(),driver,'-o',exe],check=True)
    inputs=[]; actual=[]
    for row in subprocess.check_output([exe],text=True).splitlines():
        product,stocked,flags=row.split()
        inputs.append(f'{product} {stocked}')
        bits=int(flags)
        assert not bits & (bits-1)
        actual.append(ids[bits.bit_length()-1] if bits else '-')
    expected=subprocess.check_output(['java',ref],input='\n'.join(inputs)+'\n',text=True).splitlines()
    assert len(actual)==len(expected)>0
    for row,a,b in zip(inputs,expected,actual):assert a==b,(row,a,b)
    print('PASS',len(actual),'Java crafting achievement comparisons including missing ingredients')
