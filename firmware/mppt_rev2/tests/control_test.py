from pathlib import Path
import os, shutil, subprocess
root=Path(__file__).resolve().parents[1]
zig=shutil.which("zig") or str(Path(os.environ["TEMP"])/"mppt-zig16/ziglang/zig.exe")
builds = [
    (67,["SOFT54","BENCH55","BENCH56","CONTROL57","BENCH58","BENCH60","BENCH61","BENCH62","BENCH64","BENCH65","BENCH66","BENCH67"],False),
    (66,["SOFT54","BENCH55","BENCH56","CONTROL57","BENCH58","BENCH60","BENCH61","BENCH62","BENCH64","BENCH65","BENCH66"],False),
    (65,["SOFT54","BENCH55","BENCH56","CONTROL57","BENCH58","BENCH60","BENCH61","BENCH62","BENCH64","BENCH65"],False),
    (64,["SOFT54","BENCH55","BENCH56","CONTROL57","BENCH58","BENCH60","BENCH61","BENCH62","BENCH64"],False),
    (62,["SOFT54","BENCH55","BENCH56","CONTROL57","BENCH58","BENCH60","BENCH61","BENCH62"],False),
    (61,["SOFT54","BENCH55","BENCH56","CONTROL57","BENCH58","BENCH60","BENCH61"],False),
    (60,["SOFT54","BENCH55","BENCH56","CONTROL57","BENCH58","BENCH60"],False),
    (59,["SOFT54","BENCH55","BENCH56","CONTROL57","BENCH58","BENCH59"],False),
    (58,["SOFT54","BENCH55","BENCH56","CONTROL57","BENCH58"],False),
    (57,["SOFT54","BENCH55","BENCH56","CONTROL57"],True),
    (56,["SOFT54","BENCH55","BENCH56"],False),
    (55,["SOFT54","BENCH55"],False),
    (54,["SOFT54"],True),
    (53,["BENCH53"],False),
    (52,[],True),
]
builds.insert(0,(68,builds[0][1]+["BENCH68"],False))
if (root/"build/mppt_rev2_v69_dc.hex").exists():
    builds.insert(0,(69,builds[0][1],False))
if (root/"build/mppt_rev2_v70_dc.hex").exists():
    builds.insert(0,(70,builds[0][1]+["BENCH70"],False))
for version,defs,solar in builds:
  for mode in (["dc","solar"] if solar else ["dc"]):
    flags=["-D"+d for d in defs]
    if mode=="solar": flags.append("-DSOLAR52")
    name=f"{mode}{version}"
    exe=root/"build"/("test52_"+name+".exe")
    sources=(["control/direct66.c","tests/direct66.c"] if version in (66,67,68,69,70) else
             ["control/controller.c","control/mppt.c","tests/control_test.c"])
    subprocess.run([zig,"cc","-std=c11","-Icontrol",*flags,*sources,
                    "-o",str(exe)],cwd=root,check=True)
    subprocess.run([str(exe)],check=True)
    p=root/"build"/f"mppt_rev2_v{version}_{mode}.hex"
    b=bytearray()
    rows=[bytes.fromhex(x[1:]) for x in p.read_text().splitlines()]
    assert rows[0].hex()=="020000040800f2" and rows[-1].hex()=="00000001ff"
    for row in rows[1:-1]:
        assert sum(row)%256==0 and len(row)==row[0]+5 and row[3]==0
        assert int.from_bytes(row[1:3],"big")==len(b)
        b.extend(row[4:-1])
    assert b==p.with_suffix(".bin").read_bytes()
    vectors=[int.from_bytes(b[i*4:i*4+4],"little") for i in (1,2,34,44)]
    assert len(set(vectors))==4 and all(v&1 and 0x8000000<v<0x8000000+len(b) for v in vectors)
    print(name,"control, HEX, vectors OK")
