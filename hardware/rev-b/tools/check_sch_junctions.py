"""Schematic junction audit. Reads the saved KiCad schematic only.
Flags a wire end that lands inside another wire without a junction dot, a point where three
or more wire ends meet without one. Pin connections are left to KiCad ERC."""
import re
from pathlib import Path
root=Path(__file__).resolve().parents[1]
(root/'qa').mkdir(exist_ok=True)
name='Hickok-Pod-RevB.kicad_sch'
s=(root/name).read_text(encoding='utf-8')
num=r'(-?[\d.]+)'
wires=[tuple(round(float(v),4) for v in m.groups()) for m in re.finditer(r'\(wire\s*\(pts\s*\(xy '+num+' '+num+r'\)\s*\(xy '+num+' '+num+r'\)',s)]
dots={tuple(round(float(v),4) for v in m.groups()) for m in re.finditer(r'\(junction\s*\(at '+num+' '+num+r'\)',s)}
assert len(wires)>800 and len(dots)>150,(len(wires),len(dots))
ends={}
for a,b,c,d in wires:
    for p in ((a,b),(c,d)):ends[p]=ends.get(p,0)+1
def inside(p,w):
    a,b,c,d=w
    if p in ((a,b),(c,d)):return False
    if abs(a-c)<1e-6:return abs(p[0]-a)<1e-6 and min(b,d)<p[1]<max(b,d)
    if abs(b-d)<1e-6:return abs(p[1]-b)<1e-6 and min(a,c)<p[0]<max(a,c)
    return False
bad=[]
for p,n in ends.items():
    mid=sum(inside(p,w) for w in wires)
    if (mid or n>=3) and p not in dots:bad.append(('no dot',p))
msg=f'{"PASS" if not bad else "FAIL"}. {name} {len(bad)} {bad}\n'
(root/'qa/schematic-junctions.txt').write_text(msg,encoding='utf-8')
print(msg+f'{len(wires)} wires, {len(dots)} junction dots read.')
raise SystemExit(1 if bad else 0)
