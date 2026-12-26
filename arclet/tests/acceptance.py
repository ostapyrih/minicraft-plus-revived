"""Release checks independent of the number of cases in each fixture."""
from collections import Counter
import hashlib

# src/client/java/minicraft from 65420db46b8a32fdc81182d1eb7468e959051671.
# Independent of inventory regeneration. Normalize Windows checkout line endings.
PIN = '0c3dcc89cac5daf19384f76b1c325b524084821c13078100cf6bd7a1864a5e07'


def fingerprint(root):
    digest = hashlib.sha256()
    for path in sorted(root.rglob('*.java'), key=lambda p: p.relative_to(root).as_posix()):
        digest.update(path.relative_to(root).as_posix().encode() + b'\0')
        digest.update(path.read_bytes().replace(b'\r\n', b'\n') + b'\0')
    return digest.hexdigest()


def verify_source(root):
    if fingerprint(root) != PIN:
        raise SystemExit('Java oracle differs from the pinned client. Review the upstream revision first.')


def blockers(records, counts, movement, differences):
    if not records:
        raise ValueError('Empty gameplay inventory')
    if len({r[0] for r in records}) != len(records):
        raise ValueError('Duplicate gameplay symbol')
    reasons = Counter()
    for symbol, native, key, status in records:
        if status != 'paired':
            reasons[status.split(':')[0].split(' ')[0]] += 1
        elif not native or native == '-' or not key or key == '-' or counts.get(key, 0) <= 0:
            reasons['missing evidence'] += 1
        elif key in differences:
            reasons['numeric mismatch'] += 1
    if movement:
        reasons['movement inputs with differences'] = movement
    return reasons
