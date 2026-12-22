"""The SDK compiles one WASM source. Project that source from native gameplay, not a second port."""
from pathlib import Path
import argparse
ROOT=Path(__file__).resolve().parents[1]
def shared():
    src=ROOT/'src'
    return sorted([*src.glob('domain_*.cpp'), *src.glob('coop_*.cpp')])
def main(check):
    out=ROOT/'server/generated_domain.inc'
    text='// Generated WASM-only bridge; native compiles each of these separately.\n'+''.join(
        '#include "../src/'+s.name+'"\n' for s in shared())
    if check:
        if not out.exists() or out.read_text()!=text:raise SystemExit('WASM source list stale; run tools/prepare.py prepare')
    else:out.write_text(text)
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--check',action='store_true');main(p.parse_args().check)
