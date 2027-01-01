'''Verify the Rev B power routes using the KiCad XML. No source or load simulation.

Run python hardware/rev-b/tools/check_power.py with kicad-cli on PATH.
Always export a fresh netlist so the report reflects the saved schematic.
'''
from pathlib import Path
from xml.etree import ElementTree as ET
import csv
import subprocess

root = Path(__file__).resolve().parents[1]
qa = root / 'qa'
qa.mkdir(exist_ok=True)

def pins(path):
    tree = ET.parse(path)
    return {p.get('ref') + '.' + p.get('pin'): n.get('name')
            for n in tree.findall('./nets/net') for p in n.findall('node')}

netlist = qa / 'netlist.xml'
subprocess.run(['kicad-cli', 'sch', 'export', 'netlist', '--format', 'kicadxml',
                '-o', netlist, root / 'Hickok-Pod-RevB.kicad_sch'], check=True)
p = pins(netlist)
mw, pod, uart, switched = (p[k] for k in ('PS2.4','TP1.1','J10.2','U13.1'))
assert (mw, pod, uart, switched) == ('/MW_5V','HOST_5V','/CYD_5V','/CAL_SW')
for name, group in [(mw, 'PS2.4 J4.1 J5.1'), (uart, 'J5.2 J10.2 U13.4 R8.1 R9.1'),
                    (switched, 'U13.1 J4.3'), (pod, 'J4.2 TP1.1 C18.1 U10.2 C16.1 C1.1 PS1.1')]:
    actual = {k for k, v in p.items() if v == name}
    assert actual == set(group.split()), (name, actual)
assert {p[k] for k in ('PS2.3','J10.1','TP2.1','TP7.1')} == {'HOST_GND'}
for k in ('J10.3','J10.4','J5.3'):
    assert p[k].startswith('unconnected-') and list(p.values()).count(p[k]) == 1
rows = list(csv.DictReader((root/'RevB-harness.csv').open(encoding='utf-8-sig')))
for j in ('J4','J5'):
    labels = [r['Signal'] for r in rows if r['Connector']==j]
    nets = [p[f'{j}.{i}'].lstrip('/') for i in (1,2,3)]
    if j=='J5':
        nets[2] = 'PARK'
    assert nets == labels, (nets, labels)

def reached(start, j4, j5, u13):
    edges = [(p['J4.2'], p['J4.'+j4]), (p['J5.2'], p['J5.'+j5])]
    if u13:
        edges.append((p['U13.4'], p['U13.1']))
    nodes = {start}
    for _ in edges:
        for a,b in edges:
            if a in nodes or b in nodes:
                nodes.update((a,b))
    return nodes

for on in (False,True):
    assert {uart,pod} <= reached(mw,'1','1',on)
    cal = reached(uart,'3','3',on)
    assert mw not in cal and (pod in cal) == on
    assert pod not in reached(mw,'3','3',on)
    assert uart not in reached(mw,'1','3',on)
    assert mw in reached(uart,'3','1',on)
report = [
    'PASS. Static connectivity from KiCad XML. Model includes shunts and U13 as an ideal open or closed switch.',
    'NORM 1-2 / 1-2. PS2 feeds both J10.2 and HOST_5V regardless of U13 state. USB must stay disconnected.',
    'CAL 2-3 / 2-3. J10.2 reaches HOST_5V only with U13 enabled. PS2.4 is separate in both states.',
    'J4 NORM / J5 CAL leaves the CYD without the intended feed. J4 CAL / J5 NORM ties P2 to PS2. Both combinations forbidden.',
    'No prediction of physical switch behavior, leakage, phantom powering, cable loss, startup or USB safety.'
]
(qa/'power-check.txt').write_text('\n'.join(report)+'\n',encoding='utf-8')
print('\n'.join(report))
