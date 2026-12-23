from pathlib import Path
import tempfile, subprocess, shutil, os

root = Path(__file__).resolve().parent
zig = shutil.which("zig") or str(Path(os.environ["TEMP"]) / "mppt-zig16/ziglang/zig.exe")
p = root / "build/mppt_rev2_v32_pa7_pb0_logic_only.hex"
rows = [bytes.fromhex(s[1:]) for s in p.read_text().splitlines()]
assert all(sum(r)%256 == 0 and len(r)==r[0]+5 for r in rows)
assert rows[0].hex()=="020000040800f2" and rows[-1].hex()=="00000001ff"
assert b"".join(r[4:-1] for r in rows if r[3]==0)==p.with_suffix(".bin").read_bytes()
s = (root/"main.c").read_text(encoding="utf8")
a = s.index("static unsigned scope_state;")
mock = """
#include <assert.h>
#include "board.h"
static unsigned regs[32], mask;
#define TIM3_REG(x) regs[(x)/4]
#define BIT(x) (1u<<(x))
static void disable_half_bridges(void){mask=0;}
static void gpio_mode(mppt_pin p,unsigned m){
    assert(m==10 && ((p.port=='A'&&p.bit==7)||(p.port=='B'&&!p.bit)));
    mask |= BIT(p.bit);
}
""" + s[a:s.index("\n}",a)+2] + """
int main(int argc,char **argv){
    (void)argv;
    for(int i=0;i<2999;i++) scope32(0,0,0,1);
    assert(!mask);
    scope32(0,0,0,0);
    assert(!mask);
    scope32(24,24,0,1);
    assert(mask==129 && regs[0]==1 && regs[8]==0x110);
    assert(regs[6]==0x6000 && regs[7]==0x70);
    assert(regs[11]==132 && regs[14]==119 && regs[15]==56);
    scope32(argc==1?25:0,argc==2?25:0,argc==3,1);
    scope32(0,0,0,1);
    assert(!mask && !regs[0] && !regs[8] && scope_state==2);
}
"""
with tempfile.TemporaryDirectory() as d:
    c = Path(d)/"check.c"
    c.write_text(mock)
    exe = str(c.with_suffix(".exe"))
    subprocess.run([zig,"cc","-I.",str(c),"-o",exe],cwd=root,check=True)
    for i in range(3):
        subprocess.run([exe]+["x"]*i,check=True)
print("HEX/BIN, pin selection, timer and three latch paths passed")
