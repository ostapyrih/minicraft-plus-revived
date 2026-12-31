"""Drive local recovery via real controller UI; corrupt only disposable synthetic test files."""
from pathlib import Path
import tempfile,subprocess,sys,zlib
sim=Path(sys.argv[1]).resolve();H=Path(__file__).parent
def run(d,mode,keys):
    pad=d/'in';pad.write_text(''.join(f'{3*i} {k}\n{3*i+1} -\n' for i,k in enumerate(keys,1)))
    subprocess.run([sim,'--display',mode,'--input',pad,'--saves',d,'--frames',str(len(keys)*3+6)],check=True)
def named(d,s):return d/(s.encode().hex()+'.named')
with tempfile.TemporaryDirectory() as work:
    for mode in ('mono','color'):
        d=Path(work)/mode;d.mkdir()
        a=named(d,'map_a');b=named(d,'map_b');restore=named(d,'restore_a')
        def use(keys):run(d,mode,keys)
        subprocess.run([sim,'--display',mode,'--input',H/'collect.input','--saves',d,'--frames','80'],check=True)
        old=a.read_bytes();assert not restore.exists()
        use(['LEFT','DOWN','A','DOWN']);other=b.read_bytes()
        use(['LEFT','RIGHT','A']);stamp=restore.read_bytes()
        assert stamp==old
        assert int.from_bytes(stamp[-4:],'little')==zlib.crc32(stamp[:-4],ord('a'))
        use(['LEFT','A','LEFT','UP','UP']);new=a.read_bytes();assert old!=new and restore.read_bytes()==stamp
        # Both destructive choices require a separate confirmation; B leaves BOTH objects untouched.
        use(['LEFT','RIGHT','A','B']);use(['LEFT','RIGHT','DOWN','A','B'])
        assert a.read_bytes()==new and restore.read_bytes()==stamp
        # Damaged backup and other-slot backup never replace a good primary.
        broken=bytearray(stamp);broken[-1]^=1;restore.write_bytes(broken)
        use(['LEFT','RIGHT','DOWN','A','A']);assert a.read_bytes()==new
        backupB=named(d,'restore_b');backupB.write_bytes(stamp)
        use(['LEFT','DOWN','RIGHT','DOWN','A','A']);assert b.read_bytes()==other
        # Damaged current save won't overwrite a valid restore point. An explicit restore repairs it.
        restore.write_bytes(stamp);a.write_bytes(b'damaged test primary')
        use(['LEFT','RIGHT','A','A']);assert restore.read_bytes()==stamp and a.read_bytes()==b'damaged test primary'
        use(['LEFT','RIGHT','DOWN','A','A']);assert a.read_bytes()==old and b.read_bytes()==other
        use(['LEFT','A'])
        from resume import check_resume
        check_resume(old,a.read_bytes(),15)
        assert restore.read_bytes()==stamp
        print(f'PASS {mode}: checkpoint from earned real save, independent later progress, both cancels, damaged backup, wrong-slot backup, broken primary recovery and durable reopen.',flush=True)
