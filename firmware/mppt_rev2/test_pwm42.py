"""Host checks of V42 control, timer register writes and boot vectors."""
from pathlib import Path
import os, shutil, subprocess, tempfile, sys
v51='--v51' in sys.argv
v50='--v50' in sys.argv or v51
v49='--v49' in sys.argv or v50
v48='--v48' in sys.argv or v49
v47='--v47' in sys.argv or v48
v46='--v46' in sys.argv or v47
v45='--v45' in sys.argv or v46
v44='--v44' in sys.argv or v45
v43='--v43' in sys.argv or v44
root=Path(__file__).resolve().parent
zig=shutil.which('zig') or str(Path(os.environ['TEMP'])/'mppt-zig16/ziglang/zig.exe')
drive=(root/'drive42.h').read_text()
if v44:
    main=(root/'main.c').read_text(encoding='utf8')
    start=main.index('static void service44(void)\n{')
    drive+="""
enum {MPPT_V_PV=0};
static unsigned current_zero, fault37, cv_overvoltage;
#ifdef MPPT_BENCH46
#include "load38.h"
#else
enum {DRIVE38=2};
static struct {unsigned state, fold;} load={DRIVE38,0};
#endif
static unsigned adc_read(unsigned channel){return channel ? 2580 : 1142;}
""" + main[start:main.index('\n#endif',start)]
for op in ('cpsid','cpsie'):
    drive=drive.replace('__asm volatile ("'+op+' i" ::: "memory");','')
src=r"""
#include <stdint.h>
#include <assert.h>
#define MPPT_BENCH40
#define BIT(n) (1u<<(n))
#include "limits39.h"
#ifdef MPPT_BENCH44
#include "target44.h"
enum {CV_REF=CENTER44,MPPT_V_BAT=1};
#else
enum {CV_REF=52850,CV_TARGET_MV=52900,RAW_TRIP=53700,MPPT_V_BAT=1};
#endif
#include "pwm42.h"
static unsigned t3[32],t1[32],t4[32],a2[32],regs[65536],previous37;
#define TIM3_REG(o) t3[(o)/4]
#define MASTER37(o) t1[(o)/4]
#define COUNT37(o) t4[(o)/4]
#define ADC2_REG(o) a2[(o)/4]
static unsigned *reg(unsigned addr) {
    if(addr==0x40000024u) ++regs[0x24];
    return regs+(addr&65535);
}
#define REG32(a) (*reg(a))
""" + drive + r"""
int main(void) {
#ifdef MPPT_BENCH48
    pv48.floor=15000;
    for(int k=0;k<120;k++){
        int t=pvbound48(20000,36);
        int peak=k<60 ? 25 : 19;
        int delta=t-peak;
        track48(20000,(k<60?500:330)-delta*delta,1,t,0,0);
        /* 20 mW per squared tick, 65 mW noise band: two ticks
         * give the first observable loss on this synthetic curve. */
        if(k%60>20)assert((int)pv48.cap>=peak-2 && (int)pv48.cap<=peak+2);
    }
    unsigned saved=pv48.cap;
    track48(20000,500,1,saved,1,0);
    assert(pv48.cap==saved && pv48.state==LIMITED48);
    assert(pvbound48(13000,36)<saved);
    track48(13000,400,1,10,0,0);
    assert(pv48.state==SAG48);
    track48(20000,400,0,0,0,0);
    track48(20000,0,1,16,0,0);
    assert(pv48.state==INVALID48);
#ifdef MPPT_BENCH49
    open49=23632;
    track48(23000,340,0,0,0,0);
    assert(pvbound48(22886,40)==40);
    track48(22886,340,1,40,0,0);
    assert(pv48.state==SAT49 && pv48.cap==40);
    assert(pvbound48(19500,40)==40 && !stiff49);
    assert(pvbound48(13000,40)<=20);
    track48(23000,340,0,0,0,0);
    pv48.floor=15000;
#else
    pv48.cap=36;pv48.floor=0;
#endif
#endif
#ifdef MPPT_BENCH46
    for(unsigned r=490;r<=1250;r+=760){
        struct load38 x={0};
        unsigned mv=8040;
        assert(allow38(&x,0,2000,0));
        assert(!allow38(&x,1,mv,0));
        for(unsigned ms=1;ms<=25;ms++){
            mv-=mv*5/r;
            unsigned raw=ms%3==0 ? 0 : mv*4095/(r*6600);
            int on=allow38(&x,ms+1,mv,raw);
            assert(on==(ms==25));
        }
        assert(x.result==1 && x.state==DRIVE38);
        for(unsigned t=27;t<57;t++)allow38(&x,t,52000,0);
        assert(x.state==IDLE38 && x.result==7);
    }
    struct load38 x={0};
    for(unsigned t=0;t<200;t++) assert(!allow38(&x,t,8040-t,0));
    assert(x.state==IDLE38 && x.result==2);
    for(unsigned t=200;t<205;t++)allow38(&x,t,7000,4);
    assert(x.result==8 && x.state==DRIVE38);
    x=(struct load38){0};
    for(unsigned t=0;t<=25;t++)allow38(&x,t,8040-t*30,0);
    assert(x.state==VERIFY46 && !allow38(&x,26,14000,0) && x.result==4);
    x=(struct load38){0};
    for(unsigned t=0;t<=25;t++)allow38(&x,t,8040-t*30,0);
    for(unsigned t=26;t<=30;t++)allow38(&x,t,9500,3);
    assert(x.result==6 && x.state==DRIVE38);
    assert(!allow38(&x,31,9500,CC39));
    x=(struct load38){0};
    for(unsigned t=0;t<=25;t++)assert(!allow38(&x,t,8040-t*250,3));
    assert(x.result==3);
    load.state=DRIVE38;
#endif
#ifdef MPPT_BENCH45
    struct guard45 g={0};
    assert(!watch45(&g,UINT32_MAX-499,23632,1350,0,18,0,1));
    assert(!watch45(&g,499,23632,1350,0,18,0,1));
    assert(watch45(&g,500,23632,1350,0,18,0,1)==STALLED45);
    assert(watch45(&g,600,0,0,0,0,4,0)==STALLED45 && g.bat==1350 && g.overlap==18);
    g=(struct guard45){0};
    assert(!watch45(&g,0,22866,53167,64,35,0,1));
    for(unsigned k=1;k<100;k++)
        assert(!watch45(&g,k,22866,k%2?51353:53630,64,32,0,1));
    for(unsigned k=0;k<2;k++)assert(!watch45(&g,101,23000,29000,50,30,0,1));
    assert(watch45(&g,102,23000,29000,50,30,0,1)==COLLAPSE45);
    g=(struct guard45){0};
    for(unsigned k=0;k<2;k++){
        assert(!watch45(&g,k*100,24000,53720,20,24,1,1));
        assert(!watch45(&g,k*100+1,24000,53720,20,0,0,1));
        assert(!watch45(&g,k*100+2,24000,53000,20,0,0,1));
    }
    assert(watch45(&g,300,24000,53720,20,20,1,1)==REPEAT_OV45);
    g=(struct guard45){0};
    assert(watch45(&g,0,24000,51000,50,30,4,1)==DEADLINE45);
    g=(struct guard45){0};
    assert(watch45(&g,0,24000,51000,50,30,8,1)==BOOT45);
    for(unsigned pv=10000;pv<=30000;pv++)
        assert(width39(pv,48)<=32 && width39(pv,48)*(pv+1000)<=800000);
#endif
#ifdef MPPT_BENCH43
    assert(!use43(23571,27419,0));
    assert(use43(23571,28044,0));
    handoff43(0x1b032020,28044);
    unsigned first=demand42(23571,28044,32,1000);
    assert(first==10);
    commit42(first);
    assert(live42 && t3[15]==111);
    unsigned trace[]={27419,27117,28044,27419,26896,27419,28064};
    for(unsigned k=0;k<7;k++){
        assert(use43(23571,trace[k],pwm_mode42));
        unsigned span=demand42(23571,trace[k],32,1000);
        assert(span>=10 && span*trace[k]<=121*(trace[k]-23571));
        commit42(span);
        assert(live42 && t3[0]==129);
    }
    assert(!use43(23571,26499,1) && !use43(25000,27419,1));
    leave42();
    handoff43(0x1b032020,28077);
    assert(!demand42(23571,28077,1241,1000));
    handoff43(0,28077);
    assert(!loop42.demand);
#endif
    unsigned w=0;
    for(unsigned k=0;k<1800;k++) w=demand42(24000,52000,65,1000);
#ifdef MPPT_BENCH47
#ifdef MPPT_BENCH49
#ifdef MPPT_BENCH50
    assert(established50);
    for(unsigned k=0;k<1000;k++)
        assert(demand42(22564,43000,59,840)==40);
    assert(demand42(22564,39999,59,840)<=36 && !established50);
    assert(demand42(22564,43000,59,840)<=39);
    for(unsigned k=0;k<700;k++) w=demand42(24000,52000,65,1000);
#endif
    assert(w==40 && w+TAIL42==52);
#else
    assert(w==36 && w+TAIL42==48);
#endif
#elif defined(MPPT_BENCH45)
    assert(w==32 && w+TAIL42==44);
#else
    assert(w==65 && w+TAIL42==77);
#endif
    commit42(w);
    assert(live42 && t3[0]==129 && t3[11]==132 && t3[14]==121 && t3[15]==121-w);
#ifdef MPPT_BENCH44
    unsigned deadline=T2_42(0x34);
    regs[0x24]+=125;
    service44();
    assert(T2_42(0x34)==deadline);
    a2[0]=2;a2[19]=65;
    service44();
    assert(T2_42(0x34)>deadline && live42);
#endif
    assert(t3[8]==0x110 && !t3[2] && !t1[0]);
    unsigned cc=demand42(24000,52000,1230,1000);
    assert(loop42.mode==2 && cc<w);
    commit42(cc);assert(t3[15]==121-cc);
    assert(!demand42(24000,52000,1241,1000));
    a2[0]=1; A1_42(0)=0; adc_trip42();
    assert(!live42 && trip42==2 && !t3[0] && !(a2[1]&64));
    trip42=a2[0]=0;commit42(5);
    A1_42(0)=1;adc_trip42();assert(!live42 && trip42==1);
    trip42=0;commit42(5);T2_42(0x10)=2;timer_deadline42();
    assert(!live42 && timeout42==1 && trip42==4 && !t3[0]);
    leave42();assert(!pwm_mode42 && t3[0]==8 && t3[14]==16 && t3[15]==16);
    assert(!demand42(9999,48000,0,1000) && !demand42(30001,48000,0,1000));
    for(unsigned v=10000;v<=30000;v+=200){
        for(unsigned b=28000;b<53000;b+=100){
            unsigned n=demand42(v,b,65,1000);
            assert(n<=68);
#ifdef MPPT_BENCH43
            if(n)assert(b>=v+2500 && b>=26500 && n*b<=121*(b-v));
#else
            if(n)assert(b>=v+4000 && n*b<=121*(b-v));
#endif
        }
    }
    reset42();
#ifdef MPPT_BENCH49
    /* Input sweep above crossed the sag floor. Deliver a fresh PV
     * sample, as in the slow loop, before testing restored input. */
    assert(pv48.sag);
    track48(23189,340,1,2,0,0);
    assert(!pv48.sag);
#endif
    for(unsigned k=0;k<700;k++) w=demand42(23189,37996,44,1000);
#ifdef MPPT_BENCH47
    assert(w==36 && demand42(23189,37996,44,800)==w);
#ifdef MPPT_BENCH51
    for(int t=490;t<750;t++) assert(temperature39(t)==1000);
    assert(temperature39(750)==0 && temperature39(800)==0);
    assert(temperature39(651)==0 && temperature39(650)==1000);
    assert(limit47(temperature39(547))==CC39);
#else
    assert(temperature39(500)==1000 && temperature39(539)==805);
    assert(temperature39(600)==500 && temperature39(700)==100);
    assert(temperature39(750)==0 && temperature39(680)==0 && temperature39(650)==250);
    assert(temperature39(547)==765);
#endif
    assert(!demand42(24000,48000,60,0));
    for(unsigned k=0;k<700;k++) w=demand42(24000,48000,60,500);
    assert(w>=36 && demand42(24000,48000,650,500)<w);
    assert(temperature39(250)==1000);
    for(unsigned k=0;k<700;k++) w=demand42(24000,48000,60,1000);
#elif defined(MPPT_BENCH45)
    assert(w==32);
#else
    assert(w==47);
#endif
#ifndef MPPT_BENCH47
    assert(demand42(23189,37996,44,800)<w);
#endif
#ifdef MPPT_BENCH44
    assert(demand42(23189,52900,44,1000)>0);
    assert(!demand42(23189,RAW_TRIP,44,1000));
    /* Illustrative DCM model, no claim about actual board capacitance. */
    for(unsigned cap=47;cap<=470;cap*=10){
        double mv=46300;
        reset42();
        handoff43(0x1b032020,47499);
        for(unsigned k=0;k<24000;k++){
            unsigned raw=(unsigned)(mv*CAL_RAW/CAL_METER/20+.5)*20;
            unsigned ticks=demand42(23007,raw,(unsigned)(mv/490/1.612),1000);
#ifdef MPPT_BENCH47
#ifdef MPPT_BENCH49
            assert(ticks<=40);
#else
            assert(ticks<=36);
#endif
#elif defined(MPPT_BENCH45)
            assert(ticks<=32);
#endif
            double on=ticks*.125e-6, v=mv/1000.;
            double amps=0.80*24000.*24.*on*on*60150/(2*47e-6*(v-24));
            mv+=(amps-mv/490)*(k%5 ? 100 : 180)/cap;
            assert(raw<RAW_TRIP);
            if(k>=16000)assert(mv>METER_GOAL44-100 && mv<METER_GOAL44+100 && ticks);
        }
    }
#else
    assert(!demand42(23189,52900,44,1000));
#endif
}
"""
with tempfile.TemporaryDirectory() as d:
    c=Path(d)/'host.c'
    c.write_text(src)
    exe=str(c.with_suffix('.exe'))
    defs=['-DMPPT_BENCH43'] if v43 else []
    if v44: defs.append('-DMPPT_BENCH44')
    if v45: defs.append('-DMPPT_BENCH45')
    if v51: defs.append("-DMPPT_BENCH51")
    if v50: defs.append("-DMPPT_BENCH50")
    if v49: defs.append("-DMPPT_BENCH49")
    if v48: defs.append("-DMPPT_BENCH48")
    if v47: defs.append("-DMPPT_BENCH47")
    if v46: defs.extend(['-DMPPT_BENCH46','-DMPPT_BENCH39'])
    subprocess.run([zig,'cc',*defs,'-I.',str(c),'-o',exe],cwd=root,check=True)
    subprocess.run([exe],check=True,timeout=10)
p=root/'build/mppt_rev2_v42_continuous_cccv.hex'
if v43: p=root/'build/mppt_rev2_v43_pwm_handoff.hex'
if v44: p=root/'build/mppt_rev2_v44_cv52.hex'
if v45: p=root/'build/mppt_rev2_v45_u4_guard.hex'
if v46: p=root/'build/mppt_rev2_v46_load_check.hex'
if v47: p=root/'build/mppt_rev2_v47_cv546_bench.hex'
if v48: p=root/'build/mppt_rev2_v48_pv_po.hex'
if v49: p=root/'build/mppt_rev2_v49_cv_priority.hex'
if v50: p=root/'build/mppt_rev2_v50_cv_hold.hex'
if v51: p=root/'build/mppt_rev2_v51_thermal_ab.hex'
r=[bytes.fromhex(x[1:]) for x in p.read_text().splitlines()]
assert r[0].hex()=='020000040800f2' and r[-1].hex()=='00000001ff'
b=bytearray()
for row in r[1:-1]:
    assert sum(row)%256==0 and len(row)==row[0]+5 and row[3]==0
    assert int.from_bytes(row[1:3],'big')==len(b)
    b.extend(row[4:-1])
assert b==p.with_suffix('.bin').read_bytes()
vectors=[int.from_bytes(b[i*4:i*4+4],'little') for i in (1,2,34,44)]
assert len(set(vectors))==4 and all(v&1 and 0x8000000<v<0x8000000+len(b) for v in vectors)
print(p.name,'CC/CV, continuous timer, interrupts, timeout, HEX and vectors passed')
