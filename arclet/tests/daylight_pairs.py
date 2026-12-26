"""Actual Updater.setTime and getTime at every boundary, including the first day transition."""
import subprocess
from mechanics import H,method,J
from native_build import source_args
SYMBOL='minicraft.core.Updater#setTime(int)'
def run(t,stats):
    java=t/'TimeCases.java';code="""import java.util.*;class TimeCases{
    static final int dayLength=64800;static int time,tickCount;static boolean pastDay1;
    enum Time {Morning(0),Day(dayLength/4),Evening(dayLength/2),Night(dayLength*3/4);int tickTime;Time(int i){tickTime=i;}}
    SET GET public static void main(String[] args){try(var r=new Scanner(System.in)){while(r.hasNext()){
    int ticks=r.nextInt();pastDay1=r.nextInt()!=0;setTime(ticks);System.out.println(tickCount+" "+getTime().ordinal()+" "+(pastDay1?1:0));
    }}}}"""
    java.write_text(code.replace('SET',method('core/Updater.java','public static void setTime(int ticks)')).replace('GET',method('core/Updater.java','public static Time getTime()')))
    exe=t/'daylight';subprocess.run(['c++','-std=c++17','-O2',*source_args(),H/'daylight_driver.cpp','-o',exe],check=True)
    inputs=[f'{ticks} {old}' for n in (0,16200,32400,48600,64800,100000) for ticks in range(n-3,n+4) for old in (0,1)]
    data='\n'.join(inputs)+'\n';a=subprocess.check_output(['java',java],input=data,text=True).splitlines();b=subprocess.check_output([exe],input=data,text=True).splitlines()
    assert len(a)==len(b)==len(inputs) and a==b
    source=(J/'core/Updater.java').read_text()
    speed=next(line for line in source.splitlines() if 'int normSpeed =' in line)
    update=next(line for line in source.splitlines() if 'if (!paused) setTime(tickCount + 1);' in line)
    clock=code[:code.index('public static void main')]+speed+"""
    public static void main(String[] args) {
        long live=0,steps=0;
        try(var r=new Scanner(System.in)) {
            while(r.hasNext()) {
                int ms=r.nextInt(); boolean paused=r.nextInt()!=0;
                if(!paused)live+=ms;
                while(steps<live*normSpeed/1000){
                    UPDATE
                    steps++;
                }
                System.out.println(steps+" "+tickCount+" "+getTime().ordinal()+" "+(pastDay1?1:0));
            }
        }
    }}"""
    java.write_text(clock.replace('UPDATE',update).replace('SET',method('core/Updater.java','public static void setTime(int ticks)')).replace('GET',method('core/Updater.java','public static Time getTime()')))
    frames=[(16,0),(1,0),(999,1),(33,0),(50,0),(269899,0),(1,0),(270000,0),
            (270000,0),(269999,0),(1,0),(20,0)]
    data=''.join(f'{ms} {pause}\n' for ms,pause in frames)
    a=subprocess.check_output(['java',java],input=data,text=True).splitlines()
    b=subprocess.check_output([exe,'--clock'],input=data,text=True).splitlines()
    assert len(a)==len(b)==len(frames) and a==b,(a,b)
    stats['dayphase']=len(inputs)+len(frames)
    return stats['dayphase']
