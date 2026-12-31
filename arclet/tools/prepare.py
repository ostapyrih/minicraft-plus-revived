"""Project entry point: regenerate assets/rules before invoking the pinned SDK."""
import argparse,subprocess,sys
from pathlib import Path
p=argparse.ArgumentParser()
p.add_argument('action',choices=['prepare','check','build','bundle'])
a=p.parse_args()
here=Path(__file__).resolve().parent
for src in ('assets.py','color_assets.py','menu_assets.py','item_icons.py','fishing_tables.py','village_tables.py','rules.py','wasm_sources.py'):
    subprocess.run([sys.executable,str(here/src)]+(['--check'] if a.action=='check' else []),check=True)
if a.action=='build':
    from arclet_sdk import Project
    print(Project.open(here.parent).build())
if a.action=='bundle':
    from arclet_sdk.bundle import export
    print(export(here.parent).write(here.parent/'build'))
