"""Four independent Studio peers, from a grave created by a real unseeded-inventory survival route."""
import tempfile,subprocess,sys,os
from contextlib import nullcontext
from pathlib import Path
from native_build import source_args
from seeded_world_studio import solo,pad,SLOT
sim=Path(sys.argv[1]).resolve();h=Path(__file__).parent
with (nullcontext(os.environ['RECOVERY_TEST_WORK']) if 'RECOVERY_TEST_WORK' in os.environ else tempfile.TemporaryDirectory()) as work:
    t=Path(work);exe=t/'route'
    subprocess.run(['c++','-std=c++17','-O2',*source_args(),h/'recovery_route.cpp','-o',exe],check=True)
    rows=subprocess.check_output([exe],text=True).splitlines()
    peers=[]
    try:
        for i in range(4):
            d=t/str(i);d.mkdir();slot=d/SLOT
            if not i:
                solo(sim,d,'mono',['A','LEFT','B','DOWN','A','A',*rows[:rows.index('#dropped')]])
                subprocess.run([exe,'dropped',slot],check=True)
            steps=[(3,'DOWN'),(6,'A'),(9,'DOWN'),(12,'A')]
            steps+=[(15,'A'),(18,'A'),(76,'A')] if not i else [(15,'DOWN'),(18,'A'),(28+i*5,'A'),(59,'A')]
            steps+=[(105+i*3,'RIGHT'),(138+i*4,'A'),(175+i*3,'LEFT'),(201+i*4,'A')]
            pads=d/'commands';pad(pads,steps)
            peers.append(subprocess.Popen([sim,'--realtime','--frames','250','--display',('mono','color')[i%2],'--input',pads,'--saves',d],stdout=subprocess.DEVNULL))
        for p in peers:assert p.wait(35)==0
    finally:
        for p in peers:
            if p.poll() is None:p.kill();p.wait()
    assert not any((t/str(i)/SLOT).exists() for i in (1,2,3))
    subprocess.run([exe,'room',t/'0'/SLOT],check=True)
    old=(t/'0'/SLOT).read_bytes();solo(sim,t/'0','mono',['A','A']);assert old==(t/'0'/SLOT).read_bytes()
    print('PASS: all four Studio clients crossed into the cave and reached for the naturally created grave. Exactly one received the only three wood, no guest save; host preserved outcome on cold reopen.')
