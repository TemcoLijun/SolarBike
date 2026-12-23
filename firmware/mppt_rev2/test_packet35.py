"""Compile actual V35 pulse routine against a bounded timer/ADC model."""
from pathlib import Path
import os, shutil, subprocess, tempfile, sys
v36 = "--v36" in sys.argv
root = Path(__file__).resolve().parent
zig = shutil.which("zig") or str(Path(os.environ["TEMP"])/"mppt-zig16/ziglang/zig.exe")
s = (root/"main.c").read_text(encoding="utf8")
a = s.index("#ifdef MPPT_TIMING5\nstatic void collect_timer_update(")
b = s.index("\n#else\nstatic void bench_transfer_pulse",a)
mock = r"""
#include <stdint.h>
#include <assert.h>
#include "packet35.h"
#define MPPT_CV19
#define MPPT_TIMING5
#define MPPT_BENCH35
#define BIT(i) (1u<<(i))
static unsigned regs[32], adc[32], now, port, completed_pulses, report35, issued35;
static unsigned current_zero, cv_limited, cv_ticks=32, density=65536, block;
enum {CV_MAX_TICKS=32,DUTY_ONE=65536,CURRENT_LIMIT_COUNTS=156};
static unsigned limit_request(unsigned pv,unsigned bat){return 32;}
static unsigned *timer(unsigned off){
    if (!off && (regs[0]&1) && !block) {
        regs[0]=0;regs[4]=1;
    }
    return regs+off/4;
}
#define TIM3_REG(x) (*timer(x))
#define ADC2_REG(x) adc[(x)/4]
#define REG32(x) (*((x)==0x40000024u ? (++now,&now) : &port))
#ifdef MPPT_BENCH36
static unsigned checks36,short36,reasons36,peak36,cv_overvoltage;
static unsigned ADC_SQR3,ADC_CR2,ADC_SR=2,pv36=1160,bat36=2059;
enum {MPPT_V_PV=0,MPPT_V_BAT=1,RAW_TRIP=53700};
#define ADC_DR (ADC_SQR3 ? bat36 : pv36)
#include "packet36.h"
#endif
""" + s[a:b] + r"""
#endif
int main(void){
    assert(plan35(23511,30900,32,1,0).count==4);
    assert(plan35(23511,49000,32,1,0).count==3);
    assert(plan35(23511,51500,32,1,0).count==2);
    assert(plan35(23511,52900,32,1,0).count==1);
    assert(plan35(23511,27999,32,1,0).count==1);
    assert(plan35(23751,30900,32,1,0).count==1);
    assert(plan35(23511,30900,32,0,0).count==1);
    assert(plan35(23511,30900,32,1,62).count==1);
    now=65500;
    assert(bench_transfer_checked(23511,30900)==4);
    assert(regs[11]==47 && regs[14]==16 && regs[15]==18);
    assert(report35==0x04041e20 && issued35==1 && completed_pulses==3);
    assert(bench_transfer_checked(23511,15100)==1);
    assert(regs[15]==16 && completed_pulses==4);
#ifdef MPPT_BENCH36
    adc[0]=2;now=65536-100;
    assert(bench_transfer_checked(23410,41482)==24);
    assert(report35==0x18181e20 && checks36==5 && !short36);
    assert(regs[11]==47 && regs[14]==16 && regs[15]==18 && port==BIT(22));
    assert(peak36>41400 && peak36<41550);
    assert(packet_count36(51000)==16 && packet_count36(52000)==8);
    assert(packet_count36(52500)==4 && packet_count36(52800)==1);
    bat36=2670;
    assert(bench_transfer_checked(23410,41482)==4 && cv_overvoltage);
    assert((reasons36&16) && short36==1 && port==BIT(22));
    bat36=2059;pv36=1000;
    assert(bench_transfer_checked(23410,41482)==4 && (reasons36&8));
    pv36=1160;adc[0]=0;
    assert(bench_transfer_checked(23410,41482)==4 && (reasons36&32));
    adc[0]=2;adc[19]=62;
    assert(bench_transfer_checked(23410,41482)==1);
    adc[19]=0;
#endif
    adc[0]=1;
    assert(!bench_transfer_checked(23511,30900));
    adc[0]=0;adc[19]=156;
    assert(!bench_transfer_checked(23511,30900));
    adc[19]=0;block=1;
    assert(bench_transfer_checked(23511,30900)==1);
    assert(!bench_transfer_checked(23511,30900));
}
"""
with tempfile.TemporaryDirectory() as d:
    c=Path(d)/"check.c"
    c.write_text(mock)
    exe=str(c.with_suffix(".exe"))
    defines=["-DMPPT_BENCH36"] if v36 else []
    subprocess.run([zig,"cc",*defines,"-I.",str(c),"-o",exe],cwd=root,check=True)
    subprocess.run([exe],check=True)
p=root/("build/mppt_rev2_v36_voltage_packets.hex" if v36 else "build/mppt_rev2_v35_packet_pwm.hex")
r=[bytes.fromhex(x[1:]) for x in p.read_text().splitlines()]
assert r[0].hex()=="020000040800f2" and r[-1].hex()=="00000001ff"
assert all(sum(x)%256==0 and len(x)==x[0]+5 for x in r)
b=p.with_suffix(".bin").read_bytes()
assert b==b"".join(x[4:-1] for x in r if x[3]==0)
v=int.from_bytes(b[4:8],"little")
assert v&1 and 0x8000000<v<0x8000000+len(b)
print(p.name,"timer model, packet limits, HEX and reset vector passed")
