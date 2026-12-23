"""Compare the old and new fast paths with synthetic ADC and timer registers."""
import os
import re
import shutil
import subprocess
from pathlib import Path

root = Path(__file__).resolve().parents[1]
zig = shutil.which("zig") or str(Path(os.environ["TEMP"])/"mppt-zig16/ziglang/zig.exe")
flags = "MPPT_BENCH_PROTECTION MPPT_BENCH42 SOFT54 BENCH55 BENCH56 CONTROL57 BENCH58 BENCH60 BENCH61 BENCH62 BENCH64 BENCH65 BENCH66 BENCH67 BENCH68".split()

def read(path):
    return (root/path).read_text(encoding="utf8")

# Retain the real control decisions. Do not execute Cortex-M interrupt
# instructions or wait for an actual ADC, timer or bridge on the host.
def source(version):
    if version == 68:
        text, main = read("control/main.c").split("int main(void)")
        body = main[main.index("uint32_t pv_raw ="):main.index("sampled42:")]
        body = body.replace("goto sampled42;", "return 1;").replace("continue;", "return 0;")
        fast = """
static int step(unsigned regulation_now, uint16_t regulation_tick) {
    unsigned regulation_fault=0, regulation_pulses=0;
    unsigned adc_us=0, samples=0;
    int regulation_pulsing=0;
    unsigned regulation_interval_us=1000;
""" + body + """
    return 1;
}
"""
    else:
        text = read("v69/hardware.h").replace("#pragma once","") + read("v69/pwm.c")
        fast = read("v69/protection.c") + read("v69/mppt.c") + read("v69/can.c") + """
#define CHECK_WINDOW
static int step(unsigned now, uint16_t tick) {
    struct runtime r = {.regulation_interval_us=1000};
    return control_step(&r, now, tick);
}
"""
    text = text.replace('#include "../drive42.h"', read("drive42.h"))
    text = re.sub(r'#define REG32\(address\).*', """
static uint32_t regs[65536];
#define REG32(address) regs[(((address)>>2)&65535u)]
""", text)
    code = text + """
#include <stdio.h>
static unsigned pv_code;
#define adc_read(pin) pv_code
#define bench_transfer_checked(pv,bat) 4u
""" + fast + read("tests/trace69.inc")
    return re.sub(r'__asm volatile.*?;', '(void)0;', code)

def trace(version):
    sub = "control" if version == 68 else "v69"
    c = root/f"build/trace{version}.c"
    exe = c.with_suffix(".exe")
    c.write_text(source(version), encoding="utf8")
    subprocess.run([zig,"cc","-std=gnu11","-I"+sub,*["-D"+f for f in flags],
                    str(c),"control/direct66.c","-o",str(exe)],cwd=root,check=True)
    return subprocess.check_output([str(exe)]).splitlines()

old, new = trace(68), trace(69)
assert len(old)==len(new)>1000
for i,(a,b) in enumerate(zip(old,new)):
    assert a==b,(i,a,b)
assert {int(row.split()[1]) for row in old} >= {0,1,2,4,5}
assert any(int(row.split()[2])>0 for row in old)
print(len(old),"V68/V69 fast-path decisions match")
