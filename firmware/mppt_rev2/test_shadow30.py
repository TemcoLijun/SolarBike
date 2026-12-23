"""Rebuild and check V30 without attaching a board."""
import os
from pathlib import Path
import shutil
import subprocess
import tempfile

root = Path(__file__).resolve().parent
zig = shutil.which("zig") or str(Path(os.environ["TEMP"]) / "mppt-zig16/ziglang/zig.exe")


def run(*args):
    subprocess.run(args, cwd=root, check=True)


run("powershell", "-NoProfile", "-ExecutionPolicy", "Bypass", "-File", "build.ps1",
    "-Zig", zig, "-ChargerShadow30")
artifact = root / "build/mppt_rev2_v30_shadow_gates_off"
rows = [bytes.fromhex(r[1:]) for r in artifact.with_suffix(".hex").read_text().splitlines()]
assert rows[0].hex() == "020000040800f2" and rows[-1].hex() == "00000001ff"
binary = bytearray()
for row in rows:
    assert len(row) == row[0]+5 and sum(row) % 256 == 0
for row in rows[1:-1]:
    assert row[3] == 0 and int.from_bytes(row[1:3], "big") == len(binary)
    binary.extend(row[4:-1])
assert binary == artifact.with_suffix(".bin").read_bytes()
reset = int.from_bytes(binary[4:8], "little")
assert reset & 1 and 0x08000000 <= reset < 0x08000000 + len(binary)
source = (root / "main.c").read_text(encoding="utf8")
start = source.index("static void shadow_timer30(")
end = source.index("\n}", start) + 2
mock = """
#include "shadow30.h"
#include <assert.h>
static volatile unsigned regs[32];
#define TIM3_REG(off) regs[(off)/4]
#define BIT(n) (1u<<(n))
""" + source[start:end] + """
int main(void) {
    struct shadow30 m={0};
    for(unsigned t=0;t<12001;t++) {
        shadow30_tick(&m);
        TIM3_REG(0x20)=0xffffu;
        shadow_timer30(m.plan);
        assert(TIM3_REG(0x20)==0);
        if(!m.plan.period) { assert(!(TIM3_REG(0)&1)); continue; }
        assert(TIM3_REG(0)&1);
        assert(TIM3_REG(0x2c)==160 && TIM3_REG(0x34)==148);
        assert(TIM3_REG(0x38)==140 && TIM3_REG(0x3c)==m.plan.bat_end);
        assert(TIM3_REG(0x3c)+25<=TIM3_REG(0x38));
        assert(TIM3_REG(0x40)==0);
    }
    assert(!TIM3_REG(0));
    shadow_timer30((struct plan30){.period=160,.bat_end=50,.pv_end=50,.refresh_start=90});
    assert(!TIM3_REG(0) && !TIM3_REG(0x20));
}
"""
with tempfile.TemporaryDirectory() as tmp:
    code = Path(tmp) / "registers.c"
    code.write_text(mock, encoding="utf8")
    for test in ("charge_guard_test.c", "charger30_test.c", str(code)):
        exe = Path(tmp) / (Path(test).stem + ".exe")
        run(zig, "cc", "-std=c11", "-Wall", "-Wextra", "-Werror", "-I.",
            "boost_control.c", "charge_guard.c", "charger30.c", "shadow30.c", test,
            "-o", str(exe))
        run(str(exe))
print("V30 HEX, reset vector and mock TIM3 checks passed. No physical validation.")
