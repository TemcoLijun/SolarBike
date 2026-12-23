from pathlib import Path
import os, shutil, subprocess, tempfile
root = Path(__file__).resolve().parent
s = (root/"main.c").read_text(encoding="utf8")
zig = shutil.which("zig") or str(Path(os.environ["TEMP"])/"mppt-zig16/ziglang/zig.exe")
def block(start,end):
    a=s.index(start)
    return s[a:s.index(end,a)]
test = """
#include <stdint.h>
#include <assert.h>
#define MPPT_BENCH34
#define MPPT_FEEDBACK29
#define MPPT_CV16
#define MPPT_LOAD28
#define MPPT_NOLOAD26
""" + block("#ifdef MPPT_BENCH38\nenum { CAL_RAW = 52324", "\n#else\nstatic int cv_drive") + """
#endif
""" + block("enum { L2_ISAT_CONFIG_MA", "#else\nstatic unsigned cv_ticks") .replace("#ifdef MPPT_STABLE25","#if 1") + """
#endif
""" + block("static unsigned limit_mv,", "\n#else\n#ifdef MPPT_SHADOW30") + """
int main(void){
    cv_select(1);
    for(unsigned t=1;t<=200;t++) assert(feedback_drive(15100,t,0));
    assert(limit_request(23592,15100)==32);
    assert(limit_request(23592,10000)==17);
    assert(limit_request(23592,9000)==16);
    assert(limit_request(26001,15100)==0);
    for(unsigned t=201;t<=250;t++) feedback_drive(53247,t,0);
    assert(limit_request(23592,53247)==17);
    assert(!feedback_drive(53700,251,0));
    assert(!feedback_drive(53350,252,0));
    assert(feedback_drive(15100,253,0));
    assert(!feedback_drive(15100,254,1) && !width_steps && !density);
    cv_select(0);
    for(unsigned t=255;t<=500;t++) feedback_drive(15100,t,0);
    assert(limit_request(23592,15100)==17);
}
"""
with tempfile.TemporaryDirectory() as d:
    c=Path(d)/"check.c"
    c.write_text(test)
    exe=str(c.with_suffix(".exe"))
    subprocess.run([zig,"cc",str(c),"-o",exe],check=True)
    subprocess.run([exe],check=True)
print("PWM34 controller checks passed")
p=root/"build/mppt_rev2_v34_voltage_pwm.hex"
r=[bytes.fromhex(x[1:]) for x in p.read_text().splitlines()]
assert r[0].hex()=="020000040800f2" and r[-1].hex()=="00000001ff"
assert all(sum(x)%256==0 and len(x)==x[0]+5 for x in r)
assert p.with_suffix(".bin").read_bytes()==b"".join(x[4:-1] for x in r if x[3]==0)
print("HEX verified")
