"""Fresh real mixed-profile Studio processes: leave, solo, checkpoint, cold rehost and host consent.
No physical radio, credentials or board identity are simulated. The host chooses who gets an old character.
"""
import zlib, argparse, gzip, subprocess, tempfile
from pathlib import Path
from native_build import source_args
P=argparse.ArgumentParser();P.add_argument('simulator',type=Path);P.add_argument('--work',type=Path);a=P.parse_args()
sim=a.simulator.resolve()
def write_pad(path,actions):
    rows=['1 -']
    for f,k in sorted(actions):rows += [f'{f} {k}',f'{f+1} -']
    path.write_text('\n'.join(rows)+'\n')
def slot(d):return d/(b'map_a'.hex()+'.named')
def leave(frame):
    return [(frame+i*4,k) for i,k in enumerate(('B','LEFT','UP','A','DOWN','A'))]
menu=[(6,'RIGHT'),(9,'DOWN'),(12,'A')]
def host(start):return menu+[(15,'A'),(18,'A'),(start,'A')]
def guest(join,ready):return menu+[(15,'DOWN'),(18,'A'),(join,'A'),(ready,'A')]
def phase(root,number,controllers,last):
    directory=root/f'room{number}';directory.mkdir();procs=[]
    try:
        for i,(name,profile,keys) in enumerate(controllers):
            ui=directory/name;ui.mkdir();write_pad(ui/'pad',keys)
            log=(ui/'log').open('w'); saves=root/name
            cmds=[sim,'--realtime','--frames',str(last),'--display',profile,'--input',ui/'pad','--saves',saves,
                  '--snap',('92,235,345' if number==1 else '116,149,171,182,193,245'),'--out',ui]
            procs.append((subprocess.Popen(cmds,stdout=log,stderr=subprocess.STDOUT),log))
        for p,_ in procs: assert p.wait(timeout=45)==0
    finally:
        for p,log in procs:
            if p.poll() is None:p.kill();p.wait()
            log.close()
def solo(path,profile,keys):
    pad=path/'solo.pad'; write_pad(pad,[(4*i,k) for i,k in enumerate(keys,1)])
    subprocess.run([sim,'--display',profile,'--input',pad,'--saves',path,'--frames',str(4*len(keys)+8)],check=True,stdout=subprocess.DEVNULL)
def run(root):
    root.mkdir(exist_ok=True,parents=True)
    for who in ('owner','friend','newcomer'):(root/who).mkdir()
    legacy=root/'migrated';legacy.mkdir()
    previous=gzip.decompress(Path(__file__).with_name('fixtures').joinpath('nearby-guest-v17.save.gz').read_bytes())
    # Historical v17 image from the same Studio earning route, with the old guest no longer assigned a seat.
    slot(legacy).write_bytes(previous)
    solo(legacy,'color',['LEFT','A','UP','B','LEFT','UP','UP','A'])
    # The file-backed runtime rejects pre-v29 worlds without changing them.
    assert slot(legacy).read_bytes()==previous
    primary=slot(root/'owner');fixture=root/'fixture'
    subprocess.run(['c++','-std=c++17','-O2',*source_args(),Path(__file__).with_name('local_roster_test.cpp'),'-o',fixture],check=True)
    subprocess.run([fixture,primary],check=True)
    raw=primary.read_bytes()
    body=raw[:2+int.from_bytes(raw[:2],'little')]
    primary.write_bytes(body+zlib.crc32(body,ord('a')).to_bytes(4,'little'))
    def actors(raw):
        # The host can choose dense, sparse or slot-only stock for the same route.
        n=int.from_bytes(raw[:2],'little')
        body=raw[2:2+n]
        assert len(body)==n and body[6 if body[0]==33 else 1]==1
        lines=subprocess.check_output([fixture,'--decode','-'],input=body).splitlines()
        assert len(lines)==5
        rows=[tuple(map(int,row.split())) for row in lines[1:]]
        assert all(len(row)==10+207 for row in rows)
        return list(map(int,lines[0].split())),[(row[:10],row[10:]) for row in rows]
    def check(txt):
        m,ps=actors(primary.read_bytes());print(txt,m,[(p[0][0:2],p[0][-1],p[1][0],p[1][9]) for p in ps],flush=True);return m,ps
    assert all(not any(items) for _,items in actors(primary.read_bytes())[1])
    phase(root,1,[('owner','mono',host(76)+[(235,'RIGHT'),(238,'RIGHT'),(241,'RIGHT'),(244,'RIGHT'),(247,'RIGHT'),(250,'RIGHT')]+[(f,'A') for f in (253,265,277,289,301,313,325)]+[(f,'RIGHT') for f in (363,367,371,375,379,385,390,395,400,405)]+leave(567)),
        ('friend','color',guest(35,59)+[(98,'DOWN'),(101,'DOWN'),(104,'DOWN'),(107,'DOWN'),(110,'DOWN')]+[(t,'A') for t in (117,133,149,165,181,197)]+
            [(t,'DOWN') for t in (228,233,238,243,248,253)]+[(300,'B'),(460,'A'),(466,'B')]+leave(525))],604)
    m,earned=check('both left');saved=primary.read_bytes()
    assert earned[0][1][0]>=1 and earned[1][1][9]==2 and earned[0][1][9]==0
    assert not slot(root/'friend').exists()
    solo(root/'owner','color',['LEFT','RIGHT','A'])
    solo(root/'owner','mono',['LEFT','A','UP','B','LEFT','UP','UP','A'])
    _,paused=check('solo');assert primary.read_bytes()!=saved and paused[1:]==earned[1:] and paused[0][1]==earned[0][1]
    solo(root/'owner','color',['LEFT','RIGHT','DOWN','A','A'])
    assert primary.read_bytes()==saved,'explicit restore must include all actor data'
    solo(root/'owner','mono',['LEFT','A','LEFT','B','LEFT','UP','UP','A'])
    _,prior=check('restored then solo');assert prior[1:]==earned[1:] and prior[0][1]==earned[0][1]
    phase(root,2,[('owner','color',host(99)+[(136,'A'),(151,'DOWN'),(166,'A'),(180,'B'),(196,'A'),(211,'A')]+leave(272)),
      ('newcomer','mono',guest(31,74)+[(113,'RIGHT'),(250,'LEFT')]+leave(310)),
      ('friend','color',guest(54,79)+[(142,'LEFT'),(174,'RIGHT'),(190,'DOWN'),(248,'RIGHT')]+leave(315))],335)
    m,returned=check('rehost')
    assert m[:3]==[0,2,1],('cold room did not use deliberately changed transient seats',m)
    assert returned[1][1]==earned[1][1] and returned[1][0][-1]==earned[1][0][-1]+1
    assert returned[2][0][-1]==1 and not any(returned[2][1])
    assert returned[0][1]==prior[0][1] and returned[0][0]==prior[0][0]
    assert not slot(root/'friend').exists() and not slot(root/'newcomer').exists()
    print('PASS: host and guest earn different loot, both leave via UI; solo and manual restore preserve guest. Cold Studio host admits new P2 empty, cancels then explicitly gives saved A to P3; premature actions ignored.')
if a.work:run(a.work)
else:
    with tempfile.TemporaryDirectory() as d:run(Path(d))
