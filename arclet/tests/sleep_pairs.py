"""Exact pinned Bed.checkCanSleep, including the absence/presence of its wait-time notification."""
import itertools, subprocess
from native_build import source_args
from mechanics import H,method
SYMBOL='minicraft.entity.furniture.Bed#checkCanSleep(Player)'
def run(t,stats):
    java=t/'SleepCases.java'
    source="""import java.util.*;
class SleepCases {
static class Player {boolean in;}static boolean inBed(Player p){return p.in;}
static class Updater{static int tickCount;static boolean pastDay1;
static final int dayLength=64800,normSpeed=60,sleepEndTime=dayLength/8,sleepStartTime=dayLength/2+dayLength/8;}
static class Game{static List<String> notifications=new ArrayList<>();}
static class Localization{static String getLocalized(String key,int min,int sec){
if(!key.equals("minicraft.notification.cannot_sleep"))throw new AssertionError();return String.valueOf(min*60+sec);}}
RULE
public static void main(String[] args){try(var r=new Scanner(System.in)){while(r.hasNext()){
var p=new Player();p.in=r.nextInt()!=0;Updater.tickCount=r.nextInt();Updater.pastDay1=r.nextInt()!=0;
Game.notifications.clear();boolean allowed=checkCanSleep(p);
if(Game.notifications.size()>1)throw new AssertionError();System.out.println((allowed?1:0)+" "+(Game.notifications.isEmpty()?"-1":Game.notifications.get(0)));
}}}}"""
    java.write_text(source.replace('RULE',method('entity/furniture/Bed.java','public static boolean checkCanSleep(Player player)')))
    exe=t/'sleep-rule';subprocess.run(['c++','-std=c++17','-O2',*source_args(),H/'sleep_driver.cpp','-o',exe],check=True)
    ticks=[0,1,59,60,61,8099,8100,8101,16199,32399,40439,40440,40441,40499,40500,40501,64799]
    rows=list(itertools.product((0,1),ticks,(0,1)));data=''.join(' '.join(map(str,row))+'\n' for row in rows)
    ja=subprocess.check_output(['java',java],input=data,text=True).splitlines()
    na=subprocess.check_output([exe],input=data,text=True).splitlines();assert len(ja)==len(na)==len(rows)
    for row,j,n in zip(rows,ja,na):assert j==n,(row,j,n)
    stats['bedPermission']=len(rows);return len(rows)
