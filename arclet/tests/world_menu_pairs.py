"""Run upstream seed parsing, recipe eligibility and stable sort on the same fixtures."""
from pathlib import Path
import subprocess,tempfile
from native_build import source_args

client=Path(__file__).resolve().parents[2]/'src/client/java/minicraft'
def extract(file,start,end):
    text=(client/file).read_text()
    i=text.index(start)
    return text[i:text.index(end,i)]

seed=extract('screen/WorldGenDisplay.java','public static OptionalLong getSeed()', 'public static InputEntry makeWorldNameInput').replace('worldSeed.getUserInput()','input')
sort=extract('screen/RecipeMenu.java','recipes.sort(', 'return RecipeEntry.useRecipes')
eligible=extract('item/Recipe.java','public boolean checkCanCraft(Player player)', '// (WAS)')
java='''import java.util.*;
import java.util.regex.Pattern;
class Oracle {
    static String input;
    static class Game { static boolean isMode(String mode){return false;} }
    static class Items { static String get(String key){return key;} }
    static class Player {
        int[] stock;
        Player getInventory(){return this;}
        int count(String key){return stock[Integer.parseInt(key)];}
    }
    static class Recipe {
        int id; boolean canCraft;
        Map<String,Integer> costs=new LinkedHashMap<>();
        ELIGIBLE
    }
    SEED
    public static void main(String[] args) {
        for(String s:args){
            input=s;
            try {
                OptionalLong result=getSeed();
                System.out.println(result.isPresent()?Long.toUnsignedString(result.getAsLong()):"random");
            } catch(NumberFormatException e){System.out.println("invalid");}
        }
        Scanner in=new Scanner(System.in);
        while(in.hasNextInt()) {
            Player player=new Player();
            player.stock=new int[in.nextInt()];
            for(int i=0;i<player.stock.length;i++)player.stock[i]=in.nextInt();
            List<Recipe> recipes=new ArrayList<>();
            for(int n=in.nextInt();n>0;n--) {
                Recipe r=new Recipe();
                r.id=in.nextInt();
                for(int j=0;j<4;j++) {
                    String k=in.next(); int q=in.nextInt();
                    if(q!=0) r.costs.put(k,q);
                }
                recipes.add(r);
            }
            SORT
            for(Recipe r:recipes)System.out.print(r.id+" ");
            System.out.println();
        }
    }
}'''.replace('SEED',seed).replace('ELIGIBLE',eligible).replace('SORT',sort)
cpp=r'''#include "domain/menu_model.h"
#include <cassert>
#include <cstdio>
using namespace play;
int main(int argc,char **argv){
    for(int i=1;i<argc;++i){
        uint64_t value=0;
        switch(parseSeed(argv[i],value)){
        case SeedResult::Invalid:puts("invalid");break;
        case SeedResult::Random:puts("random");break;
        case SeedResult::Value:printf("%llu\n",(unsigned long long)value);break;
        }
    }
    for(int k=0;k<64;++k){
        State s{};
        printf("%d ",int(ITEM_COUNT));
        for(int i=0;i<ITEM_COUNT;++i){
            s.items[i]=k==0?0:k==1?999:(k*37+i*11)%13;
            printf("%u ",unsigned(s.items[i]));
        }
        MenuRows rows;
        Pack batch{};
        for(int i=0;i<ITEM_COUNT;++i){
            if(s.items[i])batch.add(Item(i),1);
            if(batch.count==BagSlots || i+1==ITEM_COUNT){
                rows.inventory(batch);
                assert(rows.count==batch.count);
                for(int j=0;j<rows.count;++j)assert(rows.ids[j]==batch.slots[j].item);
                batch=Pack{};
            }
        }
        unsigned stations=k<2?255:1|(1u<<(k%8));
        rows.crafting(s,stations);
        printf("%d ",rows.count);
        for(int i=0;i<NR;++i){
            auto &r=recipes[i];
            if(stations & (1u<<r.station))
                printf("%d %d %d %d %d %d %d %d %d ",i,r.a,r.qa,r.b,r.qb,r.c,r.qc,r.d,r.qd);
        }
        printf("\n");
        for(int i=0;i<rows.count;++i)fprintf(stderr,"%d ",rows.ids[i]);
        fprintf(stderr,"\n");
    }
}'''
cases=['','-','0','-0','-1','256','00123','-987654321123456789','9223372036854775807',
       '9223372036854775808','-9223372036854775808','12345678901234567890','World','aZ99','--1','!#%+']
with tempfile.TemporaryDirectory() as work:
    d=Path(work)
    (d/'Oracle.java').write_text(java)
    (d/'menu.cpp').write_text(cpp)
    subprocess.run(['javac',d/'Oracle.java'],check=True)
    subprocess.run(['c++','-std=c++17',*source_args(),d/'menu.cpp','-o',d/'menu'],check=True)
    proc=subprocess.run([d/'menu',*cases],capture_output=True,check=True,text=True)
    rows=proc.stdout.splitlines()
    actual=rows[:len(cases)]+proc.stderr.splitlines()
    expected=subprocess.check_output(['java','-cp',d,'Oracle',*cases],text=True,
        input='\n'.join(rows[len(cases):])).splitlines()
    for i,(a,b) in enumerate(zip(actual,expected,strict=True)):
        assert a==b,(i,a,b)
    print('PASS',len(cases),'Java seeds and 64 survival recipe lists, stock filters and stable IDs')
