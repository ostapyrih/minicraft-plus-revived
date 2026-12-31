"""Use Menu.tick's match scan and page-index update on the two native lists."""
from pathlib import Path
import tempfile,subprocess,re
from native_build import source_args

client=Path(__file__).resolve().parents[2]/'src/client/java/minicraft'
menu=(client/'screen/Menu.java').read_text()
scan=menu[menu.index('listSearcher.clear();'):menu.index('if (selectionSearcher != 0) {',menu.index('listSearcher.clear();'))]
scan=scan[:scan.rindex('listSearcher.add(i);')+len('listSearcher.add(i);')]+'}}'
page=menu[menu.index('int listPosition = listPositionSearcher'):menu.index('int difference = position - selection;')]
limit=re.search(r'LIMIT_TYPING_SEARCHER = (\d+);',menu)[1]
java='''import java.util.*;
class Search {
    record ListEntry(String label){public String toString(){return label;}}
    public static void main(String[] args) {
        Scanner lines=new Scanner(System.in);
        while(lines.hasNextLine()){
            var entries=new ArrayList<ListEntry>();
            for(String label:lines.nextLine().split(" ")) entries.add(new ListEntry(label));
            System.out.print(LIMIT+" ");
            for(String typingSearcher:args){
                int selection=2, selectionSearcher=0,listPositionSearcher=0;
                var listSearcher=new ArrayList<Integer>();
                SCAN
                selection+=selectionSearcher;
                System.out.print(selection+"/"+listSearcher.size()+" ");
                for(int speed:new int[]{-1,-1,1,1,1,-1}){
                    if(!listSearcher.isEmpty()){
                        PAGE
                        selection=position;
                    }
                    System.out.print(selection+" ");
                }
            }
            System.out.println();
        }
    }
}'''.replace('LIMIT',limit).replace('SCAN',scan).replace('PAGE',page)
cpp=r'''#include "domain/menu_model.h"
#include <cstdio>
using namespace play;
int main(int argc,char **argv){
    State state{};
    for(auto &qty:state.items)qty=10;
    for(int k=-4;k<9;++k){
        MenuRows rows;
        if(k>0)rows.crafting(state,1|(1u<<(k-1)));
        else if(k==-4){
            // Preserve the full catalog stress fixture alongside the real bags.
            for(int i=0;i<ITEM_COUNT;++i) rows.ids[rows.count++]=i;
        } else {
            Pack pack{};
            int start=(k+3)*26;
            for(int i=start;i<start+26 && i<ITEM_COUNT;++i) pack.add(Item(i),1);
            pack.add(Iwoodpickaxe,1);
            rows.inventory(pack);
        }
        for(int i=0;i<rows.count;++i)
            printf("%s ",names[k>0?int(recipes[rows.ids[i]].out):int(rows.ids[i])]);
        printf("\n");
        fprintf(stderr,"%d ",MenuRows::searchLimit);
        for(int i=1;i<argc;++i){
            int selected=rows.search(argv[i],k>0,2);
            fprintf(stderr,"%d/%d ",selected,rows.matches);
            int steps[]={-1,-1,1,1,1,-1};
            for(int step:steps){
                selected=rows.pageMatch(step,k>0,selected);
                fprintf(stderr,"%d ",selected);
            }
        }
        fprintf(stderr,"\n");
    }
}'''
with tempfile.TemporaryDirectory() as work:
    d=Path(work)
    (d/'Search.java').write_text(java)
    (d/'test.cpp').write_text(cpp)
    subprocess.run(['javac',d/'Search.java'],check=True)
    subprocess.run(['c++','-std=c++17',*source_args(),d/'test.cpp','-o',d/'test'],check=True)
    args=['a','WoOD','P','plank','O','iron','stone','missing','']
    native=subprocess.run([d/'test',*args],capture_output=True,check=True)
    expected=subprocess.check_output(['java','-cp',d,'Search',*args],input=native.stdout)
    assert native.stderr==expected
    print('PASS 117 Java searches, counts and 702 previous/next selections')
