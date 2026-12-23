from pathlib import Path
import csv,re
root=Path(__file__).resolve().parents[1]
s=(root/'control/replay63.c').read_text()
period,hend,lref,gap=map(int,re.findall(r'[A-Z]+63=(\d+)',s))
model=[(gap<=i<hend,lref+gap<=i<period) for i in range(period)]
def widths(samples,step):
    return [step*n for n in (len(samples),sum(a for a,b in samples),sum(b for a,b in samples),sum(a and b for a,b in samples),sum(not(a or b) for a,b in samples))]
def read(ch):
    with (root.parent.parent/'captures/V61_four_logic'/f'ch{ch}'/'waveform.csv').open() as f:
        return [float(r['voltage_v'])>1.6 for r in csv.DictReader(f)]
a,b=read(1),read(4)
edges=[i for i in range(1,len(a)) if a[i] and not a[i-1]]
assert len(edges)>=3
target=widths(model,.125)
print('period HIN LIN overlap gap (us)',target)
for i,j in zip(edges,edges[1:]):
    ref=widths(list(zip(a[i:j],b[i:j])),.05)
    print(ref)
    assert all(abs(v-w)<.151 for v,w in zip(ref,target))
p=root/'build/mppt_rev2_v63_scope_only.hex'
rows=[bytes.fromhex(r[1:]) for r in p.read_text().splitlines()]
assert rows[0].hex()=='020000040800f2' and rows[-1].hex()=='00000001ff'
data=bytearray()
for row in rows[1:-1]:
    assert sum(row)%256==0 and row[3]==0 and row[0]+5==len(row)
    assert int.from_bytes(row[1:3],'big')==len(data)
    data.extend(row[4:-1])
assert data==p.with_suffix('.bin').read_bytes()
for i in range(1,76):
    v=int.from_bytes(data[4*i:4*i+4],'little')
    assert v&1 and 0x8000000<v<0x8000000+len(data)
print('HEX/BIN vectors OK')
