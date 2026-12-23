"""Compile actual V37 controller and simulate timer events on the host."""
from pathlib import Path
import os, shutil, subprocess, tempfile, sys
v41='--v41' in sys.argv
v40='--v40' in sys.argv or v41
v39='--v39' in sys.argv or v40
v38='--v38' in sys.argv or v39
root=Path(__file__).resolve().parent
zig=shutil.which('zig') or str(Path(os.environ['TEMP'])/'mppt-zig16/ziglang/zig.exe')
s=(root/'main.c').read_text(encoding='utf8')
def cut(start,end):
    a=s.index(start)
    return s[a:s.index(end,a)]
code=r"""
#include <assert.h>
#include <stdint.h>
#define MPPT_BENCH37
#define MPPT_BENCH36
#define MPPT_BENCH35
#define MPPT_BENCH34
#define MPPT_FEEDBACK29
#define MPPT_CV19
#define MPPT_TIMING5
#define MPPT_CV16
#define MPPT_LOAD28
#define MPPT_NOLOAD26
#define MPPT_STABLE25
#define BIT(i) (1u<<(i))
#ifdef MPPT_BENCH39
#include "limits39.h"
#endif
#ifdef MPPT_BENCH38
#include "load38.h"
#endif
""" + cut("#ifdef MPPT_BENCH38\nenum { CAL_RAW = 52324", "\n#else\nstatic int cv_drive") + """
#endif
""" + cut("enum { L2_ISAT_CONFIG_MA", "#else\nstatic unsigned cv_ticks") + """
#endif
""" + cut("static unsigned limit_mv,", "\n#else\n#ifdef MPPT_SHADOW30") + r"""
#include "packet35.h"
static unsigned t1[32],t3[32],t4[32],adc[32],port,now,disabled,fail;
static unsigned RCC_APB1ENR,RCC_APB2ENR,completed_pulses,report35,issued35;
static unsigned current_zero,checks36,short36,reasons36,peak36;
static unsigned ADC_SQR3,ADC_CR2,ADC_SR=2,bat37=2248;
#ifdef MPPT_BENCH39
enum {CURRENT_LIMIT_COUNTS=CC39,MPPT_V_PV=0,MPPT_V_BAT=1};
#else
enum {CURRENT_LIMIT_COUNTS=156,MPPT_V_PV=0,MPPT_V_BAT=1};
#endif
#define ADC_DR (ADC_SQR3 ? bat37 : 1160)
#define TIM3_REG(o) t3[(o)/4]
#define ADC2_REG(o) adc[(o)/4]
static void disable_half_bridges(void){disabled++;}
static unsigned *reg(unsigned a){
    if(a==0x40000024u){now++;return &now;}
    if(a==0x40010810u)return &port;
    if(a<0x40012c00u)return t4+(a-0x40000800u)/4;
    if(a==0x40012c00u && (t1[0]&1) && fail!=1 && fail!=2){
#ifndef MPPT_BENCH41
        assert(t1[12]==3);
#endif
        assert(t1[11]==132 && t1[12]<8 && t1[1]==64 && t3[2]==6);
        assert(t3[11]<t1[11] && t3[14]==16 && t3[15]<=18);
        t4[9]=(t4[9]+(fail==3?t1[12]:t1[12]+1))&65535;
#ifdef MPPT_BENCH41
        now+=17*(t1[12]+1);
#endif
        t1[0]=8;
    }
    return t1+(a-0x40012c00u)/4;
}
#define REG32(a) (*reg(a))
#include "packet36.h"
#include "timer37.h"
""" + cut("#ifdef MPPT_TIMING5\nstatic void collect_timer_update(", "\n#else\nstatic void bench_transfer_pulse") + r"""
#endif
int main(void){
    t3[14]=t3[15]=16;t3[11]=31;t4[9]=65530;
    assert(init37() && !disabled && !t3[8]);
    adc[0]=2; cv_select(1);
#ifdef MPPT_BENCH38
    assert(allow38(&load,1,5000,0));
    for(unsigned t=2;t<40;t++)assert(!allow38(&load,t,8100,0));
    assert(load.state==IDLE38);
    for(unsigned t=40;t<45;t++)allow38(&load,t,7800,8);
    assert(load.state==DRIVE38);
#ifdef MPPT_BENCH39
    assert(CC39==1241 && allow38(&load,45,8000,1240));
    assert(!allow38(&load,46,8000,1241));
    assert(allow38(&load,47,8000,1240));
    assert(input39(9999)==1 && input39(30001)==2);
    assert(!limit_request(9999,8000) && !limit_request(30001,8000));
    for(unsigned v=10000;v<=30000;v++){
        assert(!input39(v) && limit_request(v,8000));
#ifdef MPPT_BENCH40
        for(unsigned t=1;t<=40;t++)assert(width39(v,t)==t);
#else
        assert(width39(v,40)*(v+1000)<=990000);
#endif
    }
    assert(temperature39(500)==1000 && temperature39(501)==998);
    assert(temperature39(600)==800 && temperature39(900)==200);
    regulate39(1,1241,0);assert(current39<1000);
    for(unsigned i=2;i<=12;i++)regulate39(i,100,0);
    assert(current39==1000);
#else
    assert(!allow38(&load,45,8000,78));
    assert(!allow38(&load,46,8000,73));
    assert(allow38(&load,47,8000,66));
#endif
    for(unsigned t=48;t<78;t++)allow38(&load,t,52000,0);
    assert(load.state==IDLE38);
    load=(struct load38){0};
    for(unsigned t=1;t<=12;t++)allow38(&load,t,8000,8);
    assert(load.state==DRIVE38);
    for(unsigned t=1;t<=160;t++)feedback_drive(8885,t,0);
    assert(limit_request(23592,8885)==32);
    assert(limit_request(23592,0)==16);
    bat37=745;
#ifdef MPPT_BENCH41
    assert(bench_transfer_checked(23592,15000)>24);
#else
    assert(bench_transfer_checked(23592,15000)==24);
#endif
    assert(t3[14]==16 && t3[15]==16 && t3[11]==47);
#ifdef MPPT_BENCH41
    const int expected30=40; /* 10 trains with nine 21us refresh windows */
#else
    const int expected30=24;
#endif
    bat37=1490;adc[19]=66;
    for(unsigned t=161;t<=200;t++)feedback_drive(30000,t,0);
    assert(bench_transfer_checked(23592,30000)==expected30);
    assert(t3[11]==55);
#ifdef MPPT_BENCH39
    thermal39=temperature39(600);
    assert(bench_transfer_checked(23592,30000)==expected30 && t3[11]==47);
    thermal39=temperature39(500);
    assert(bench_transfer_checked(23592,30000)==expected30 && t3[11]==55);
#endif
    assert(!feedback_drive(52900,201,0));
    feedback_drive(0,202,1);
    collect_timer_update();completed_pulses=0;
    bat37=2248;adc[19]=0;
#endif
    for(unsigned t=1;t<=151;t++)assert(feedback_drive(45330,t,0));
#ifdef MPPT_BENCH41
    unsigned sum=0;
    bat37=1861;
    for(unsigned i=0;i<=64;i++){
        if(i) assert(feedback_drive(37500,151+i,0));
        int count=bench_transfer_checked(23189,37500);
        assert(count>24 && count<=53 && count==(report35>>24));
        assert(t3[11]==47+i/4);
        sum+=count;
    }
    collect_timer_update();
    assert(completed_pulses==sum);
    bat37=(CV_REF-350)*4095u/82500u;
    assert(bench_transfer_checked(23189,CV_REF-350)>0 && train41==1 && t3[11]<=48);
    bat37=2667;
    assert(bench_transfer_checked(23350,37500)==8 && cv_overvoltage);
    assert(!feedback_drive(53700,220,0) && !extra37);
    for(unsigned t=221;t<=520;t++)feedback_drive(37500,t,0);
    assert(extra37==64);
    feedback_drive(CV_RESUME_MV,521,0);assert(extra37==60);
    assert(!feedback_drive(45000,522,1) && !extra37);
#else
    for(unsigned i=0;i<=32;i++){
        if(i) assert(feedback_drive(45330,151+i,0));
        assert(bench_transfer_checked(23350,45330)==24);
        assert((report35&255)==32+i/4 && ((report35>>8)&255)==30+i/4);
        assert(t3[11]==47+i/4);
    }
    collect_timer_update();
    assert(completed_pulses==33*24 && !short36);
    bat37=2667;
    assert(bench_transfer_checked(23350,45330)==4 && cv_overvoltage);
    assert(!feedback_drive(53700,200,0) && !extra37);
    for(unsigned t=201;t<=400;t++)feedback_drive(45330,t,0);
    assert(extra37==32);
    feedback_drive(CV_RESUME_MV,401,0);assert(extra37==28);
    assert(!feedback_drive(45000,402,1) && !extra37);
    #endif
    for(unsigned f=1;f<=3;f++){
        fail=f;adc[0]=f==2; t1[0]=0;t3[2]=6;t3[8]=0x110;
#ifdef MPPT_BENCH39
        if(f==2){
            fault37=0;disabled=0;
            assert(!run37(0) && !fault37 && !disabled && load.fold);
            fail=0;adc[0]=2;adc[19]=66;
            assert(allow38(&load,500,45000,66) && run37(0));
            continue;
        }
#endif
        assert(!run37(0) && fault37==f && !t3[8] && !t3[2]);
    }
}
"""
with tempfile.TemporaryDirectory() as d:
    c=Path(d)/"test.c"
    c.write_text(code)
    exe=str(c.with_suffix(".exe"))
    defs=['-DMPPT_BENCH38'] if v38 else []
    if v39: defs.append('-DMPPT_BENCH39')
    if v41: defs.append('-DMPPT_BENCH41')
    if v40: defs.append('-DMPPT_BENCH40')
    subprocess.run([zig,'cc',*defs,'-I.',str(c),'-o',exe],cwd=root,check=True)
    subprocess.run([exe],check=True,timeout=10)
p=root/('build/mppt_rev2_v38_load.hex' if v38 else 'build/mppt_rev2_v37_duty.hex')
if v39: p=root/'build/mppt_rev2_v39_auto_limits.hex'
if v40: p=root/'build/mppt_rev2_v40_voltage_pwm.hex'
if v41: p=root/'build/mppt_rev2_v41_adaptive_pwm.hex'
r=[bytes.fromhex(x[1:]) for x in p.read_text().splitlines()]
assert r[0].hex()=='020000040800f2' and r[-1].hex()=='00000001ff'
b=bytearray()
for row in r[1:-1]:
    assert sum(row)%256==0 and len(row)==row[0]+5 and row[3]==0
    assert int.from_bytes(row[1:3],'big')==len(b)
    b.extend(row[4:-1])
assert b==p.with_suffix('.bin').read_bytes()
v=int.from_bytes(b[4:8],'little')
assert v&1 and 0x8000000<v<0x8000000+len(b)
print(p.name,'simulated duty, trigger and fault cases, HEX and vector passed')
