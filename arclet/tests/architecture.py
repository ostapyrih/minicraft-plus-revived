"""Prevent SDK imports in the domain, authority and pure persistence modules."""
from pathlib import Path
import json,re,subprocess,sys
ROOT=Path(__file__).resolve().parents[1]
src=ROOT/'src'
assert json.loads((ROOT/'game.json').read_text())['source']['vendored']=='src'
for group in ('domain','coop','storage'):
    for path in [*src.glob(group+'_*.cpp'),*(src/group).glob('*.h')]:
        text=path.read_text()
        assert not re.search(r'#include\s*[<"][^>\n"]*(?:arclet/|adapters/|game_ui|server\.h)',text),path
        if group=='domain':
            assert not re.search(r'#include\s*"[^"]*(?:coop/|storage/|generated/(?:art|colorart))',text),path
for file in src.rglob('*'):
    if file.is_file():
        assert not re.search(r'#include\s*"[^"]+\.cpp"',file.read_text()),file
subprocess.run([sys.executable,ROOT/'tools/wasm_sources.py','--check'],check=True)
print('PASS: dependency boundaries and WASM shared source list.')
