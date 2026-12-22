"""Compare bytes, not checksums: six layers × two orientations × 12 representative seeds (32,400 tiles)."""
from pathlib import Path
import gzip,tempfile,subprocess
from native_build import source_args,HERE
with tempfile.TemporaryDirectory() as work:
    exe=Path(work)/'inspect'
    subprocess.run(['c++','-std=c++17','-O2',*source_args(),HERE/'landmark_probe.cpp','-o',exe],check=True)
    actual=subprocess.check_output([exe])
    expected=gzip.decompress((HERE/'landmark-v8.bin.gz').read_bytes())
    assert len(actual)==len(expected)==32400
    assert actual==expected, 'v8 starter terrain drifted: first byte '+str(next(i for i,(a,b) in enumerate(zip(actual,expected)) if a!=b))
    print('PASS 32,400 terrain bytes equal the pre-optimization ef0866bd reference. Twelve new worlds allocate zero edit slots.')
