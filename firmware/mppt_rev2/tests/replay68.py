"""Compare timing limits on the V67 capture. No plant model."""
from pathlib import Path
import csv
from collections import Counter

source = Path(__file__).resolve().parents[3]/'captures/V67_20261223_114812/frames.csv'
frames = {}
delta = Counter()
with source.open() as f:
    for host, ident, data in list(csv.reader(f))[1:]:
        k = int(ident, 16)
        if k == 0x14c:
            frames.clear()
        frames[k] = bytes.fromhex(data)
        if k != 0x139 or not {0x124,0x146,0x142,0x147} <= frames.keys():
            continue
        def word(k, pos):
            return int.from_bytes(frames[k][pos:pos+2], 'little')
        if not 198 <= word(0x146,4) <= 313 or frames[0x142][0]:
            continue
        pv, bat = word(0x124,0), word(0x124,4)
        assert frames[0x147][4] == 6
        budget = min(65,1368000//(pv+1000))
        old = min(budget,118*(bat-pv)//bat*4//5)
        new = min(budget,472*(bat-pv)//(5*bat))
        assert old <= new <= old+1 and new*5*bat <= 472*(bat-pv)
        delta[new-old] += 1
assert sum(delta.values()) == 232
print('V67 snapshots, delta ticks', delta)
