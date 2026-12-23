#include <assert.h>
#include <stdio.h>
#include "controller.h"
#include "protection.h"
#include "charger.h"
static void plant(unsigned load) {
    reset42();
    double mv=35000;
#ifdef BENCH53
    mv=27000;
    assert(use43(24000,(unsigned)(mv*CAL_RAW/CAL_METER),0));
    handoff43(0x1b032020u,(unsigned)(mv*CAL_RAW/CAL_METER));
#endif
#ifdef BENCH56
    mv=27560.0*CAL_METER/CAL_RAW;
    assert(use43(24000,27560,0));
    handoff43(0x1b032020u,27560);
#elif defined(BENCH55)
    mv=25000;
    unsigned raw=(unsigned)(mv*CAL_RAW/CAL_METER);
    assert(use43(24000,raw,0));
    assert(!use43(24000,24000,0) && available54(24000,raw)==4);
    handoff43(0x1b032020u,raw);
#elif defined(SOFT54)
    assert(!use43(24000,25269,0));
    mv=24000;
    while(mv<30000 && !use43(24000,(unsigned)(mv*CAL_RAW/CAL_METER),0)) mv+=10;
    assert(mv<27000);
    handoff43(0x1b032020u,(unsigned)mv);
    printf("model handoff %.0f mV: ",mv);
#endif
    for(int i=0;i<20000;i++) {
#ifdef SOFT54
        ramp54(i/10);
        assert(use43(24000,(unsigned)(mv*CAL_RAW/CAL_METER),1));
#endif
        double ma=mv/load;
        unsigned ticks=demand42(24000,(unsigned)(mv*CAL_RAW/CAL_METER),(unsigned)(ma*4095/6600+.5),1000);
        assert(ticks<=MAX_OVER42);
#ifdef BENCH55
        assert(ticks<=available54(24000,(unsigned)(mv*CAL_RAW/CAL_METER)));
#endif
        double on=ticks*.125e-6;
        double supply=.8*24000.*24.*on*on*60150/(2*47e-6*(mv/1000-24));
        mv+=(supply-ma)*.5;
        if(i>18000) assert(mv>54300 && mv<54900);
    }
    printf("%u ohm model %.0f mV\n",load,mv);
}
#ifdef BENCH56
#include "transition56.h"
#include <stdint.h>
#include "load.h"
enum { DUTY_ONE=65536u };
static unsigned cv_overvoltage;
#include "startup.inc"
static void precharge56(void) {
    cv_select(1);
    unsigned steps=0;
    for(unsigned ms=1;ms<=151;ms++) {
        assert(feedback_drive(0x5e1f,ms,0));
        unsigned w=limit_request(0x5b86,0x5e1f);
        if(ms==150) assert(w==31);
        if(ms==151) assert(w==32);
        assert(w<=32 && w>=steps);
        steps=w;
    }
    puts("startup feedback 31 -> 32 ticks OK");
}
static void replay56(void) {
    struct transition56 s={0};
    for(unsigned n=0;n<1000;n++){
        s.last_train=1;
        assert(!qualify56(&s,n,0x5b86,n%2?0x5f9e:0x5e33,1));
    }
    assert(!use43(0x5b86,0x5f9e,0));
#ifdef BENCH65
    for(unsigned n=0;n<500;n++) {
        s.last_train=26;
        assert(!qualify56(&s,n,23451,27340,1));
    }
    assert(train_limit65(23451,27340,32,1)==8);
    assert(train_limit65(23451,27340,32,0)==4);
    assert(train_limit65(23451,22999,32,1)==4);
    assert(train_limit65(23451,34000,32,1)==4);
    assert(train_limit65(24501,27340,32,1)==4);
    assert(train_limit65(23451,27340,31,1)==4);
    unsigned hand=30100;
    handoff43(0x1a022020u,hand); ramp54(0);
    assert(demand42(23451,hand,32,1000)==20);
    reset42();
#else
    unsigned hand=27560;
#endif
    for(unsigned n=0;n<3;n++){
        s.last_train=27;
        assert(qualify56(&s,1001+n,23451,hand,1)==(n==2));
    }
    fallback56(&s,0xfffffff0u);
    for(unsigned n=0;n<103;n++){
        s.last_train=27;
        assert(qualify56(&s,0xfffffff0u+n,23451,hand,1)==(n==102));
    }
    assert(!qualify56(&s,150,23451,27560,1));
#ifdef BENCH65
    for(unsigned n=0;n<4;n++) fallback56(&s,200);
    for(unsigned n=0;n<=2002;n++){
        s.last_train=26;
        assert(qualify56(&s,200+n,23451,hand,1)==(n==2002));
    }
    puts("V65 plateau replay, train bounds, seed, backoff OK");
#endif
    puts("V55 chatter rejected, complete train, wrap and retry OK");
}
#endif
#ifdef CONTROL57
#include "policy57.inc"
#endif
#ifdef BENCH59
#include "trial59.h"
static void test59(void) {
    for(unsigned k=0;k<3;k++) {
        struct trial59 t={0};
        for(unsigned j=0;j<6;j++) assert(step59(&t,51264,40,1)==(j==5?39:40));
        assert(step59(&t,k?51800:49800,39,k!=2)==40);
        assert(step59(&t,51200,40,1)==(k==1?39:40));
        assert(step59(&t,51000,39,0)==40 && t.phase==4);
    }
    handoff43(0x1b032020,27240);
    ramp54(0);
    assert(demand42(23430,27240,30,1000)==12);
    handoff43(0x1b032020,27290);
    ramp54(0);
    assert(demand42(23430,27290,30,1000)==13);
    cap59=39;
    for(unsigned i=0;i<500;i++) assert(demand42(22866,45000,52,1000)<=39);
    assert(loop42.demand==39*256);
    cap59=40;
    reset42();
    puts("V59 restart seed, sag comparison, abort, ceiling OK");
}
#endif
#ifdef BENCH60
#include "supervisor60.h"
#ifdef BENCH61
static void test60(void) {
    struct supervisor57 s={0};
    for(int t=500;t<750;++t)
        assert(supervise60(&s,0,t,43565,1,0,0)==1000);
    assert(!supervise60(&s,500,750,43565,1,0,0));
    assert(s.pause==COOL_MAX57 && s.stops==1 && s.stop_mv==43565);
    assert(!supervise60(&s,1000,751,0,0,1,0) && s.stops==1);
    assert(!supervise60(&s,7000,601,0,0,1,0) && !s.cooling);
    assert(!supervise60(&s,7500,600,0,0,1,0) && s.cooling);
    assert(!supervise60(&s,12000,601,0,0,1,0) && !s.cooling);
    assert(!supervise60(&s,12500,600,0,0,1,0));
    assert(!supervise60(&s,17500,599,4000,0,0,0) && !s.cooling);
    assert(!supervise60(&s,18000,600,0,0,1,0));
    assert(!supervise60(&s,22999,600,0,0,1,0));
    assert(supervise60(&s,23000,600,0,0,1,0)==1000 && s.starts==1);
    assert(!supervise60(&s,24000,750,44000,1,0,0) && s.stops==2);
    assert(!supervise60(&s,24500,590,0,0,1,1));
    assert(!supervise60(&s,32000,590,0,0,1,0) && s.state==FAULT57);
    puts("V61 75 C stop / 60 C rearm, 5 s hold, interruption and fault OK");
}
#else
static void test60(void) {
    struct supervisor57 s={0};
    assert(supervise60(&s,0,500,43565,1,0,0)==1000);
    assert(!supervise60(&s,500,501,54600,1,0,0));
    assert(s.pause==COOL_LOW57 && s.stop_mv==54600 && s.stops==1);
    for(unsigned i=1;i<=40;i++) {
        unsigned scale=supervise60(&s,500+i*500,460,0,0,1,0);
        assert(!scale && !demand42(23430,27290,30,scale));
    }
    assert(!supervise60(&s,21000,450,0,0,1,0));
    assert(!supervise60(&s,21500,450,4500,0,0,0));
    assert(!supervise60(&s,22000,450,0,0,1,0));
    assert(!supervise60(&s,22499,449,0,0,1,0));
    assert(supervise60(&s,22500,449,0,0,1,0)==1000 && s.starts==1);
    handoff43(0x1b032020,27290);
    ramp54(0);
    assert(demand42(23430,27290,30,1000)==13);
    reset42();
    assert(!supervise60(&s,23000,510,44000,1,0,0));
    assert(!supervise60(&s,23500,750,0,0,1,0) && s.stops==2);
    assert(!supervise60(&s,24000,440,0,0,1,0));
    assert(!supervise60(&s,28999,440,0,0,1,0));
    assert(supervise60(&s,29000,440,0,0,1,0)==1000);
    assert(!supervise60(&s,29500,400,0,0,1,1));
    assert(!supervise60(&s,40000,400,0,0,1,0));
    puts("V60 direct stop, quiet hold, restart, escalation, latch OK");
}
#endif
#endif
#ifdef BENCH64
#include "bridge64.inc"
#endif
int main(void) {
#ifdef BENCH64
    test_bridge64();
    for(unsigned w=1;w<=65;w++) {
        unsigned h=0,l=0,both=0,off=0;
        for(unsigned i=0;i<PERIOD42;i++) {
            unsigned a=i>=1 && i<HIN42, b=i>lin_ref64(w);
            h+=a; l+=b; both+=a&&b; off+=!a&&!b;
        }
        assert(h==118 && l==14+w && both==w && off==1);
    }
    for(unsigned i=0;i<2000;i++) { ramp54(i/10); demand42(16000,54000,62,1000); }
    assert(loop42.demand==65*256);
    reset42();
    puts("V64 TIM1 CH1N/CH2N timing and closed-loop reference OK");
#elif defined(BENCH62)
    for(unsigned w=1;w<=40;w++) {
        unsigned high=0,low=0,both=0;
        for(unsigned i=0;i<PERIOD42;i++) {
            unsigned h=i<HIN42, l=i>=HIN42-w;
            high+=h;low+=l;both+=h&&l;
        }
        assert(high==119 && low==14+w && both==w && low<=54);
    }
    puts("V62 TIM3 commanded HIN, LIN and overlap sweep OK");
#endif
#ifdef BENCH60
    test60();
#endif
#ifdef BENCH59
    test59();
#endif
#ifdef BENCH56
    precharge56();
    replay56();
#endif
#ifdef CONTROL57
    test_policy57();
#else
    assert(temperature39(500)==1000 && temperature39(550)==750);
    assert(!temperature39(750) && !temperature39(660) && temperature39(650)==250);
#endif
    struct charger c={0};
    struct pack_spec s={40000,52000,54500,100,1000,200,5000};
    struct pack_sample x={0,48000,500,1,1,1,0,300};
    charge_step(&c,s,x);assert(c.state==CC && c.request_ma==500);
    x.mv=54550;x.ma=80;x.now=200;charge_step(&c,s,x);assert(c.state==CV);
    x.now=401;charge_step(&c,s,x);assert(c.state==FULL && !c.request_ma);
    x.mv=51000;charge_step(&c,s,x);assert(c.state==CC);
    x.hardware_ready=0;charge_step(&c,s,x);assert(c.state==BLOCKED && !c.request_ma);
    reset42();
    observe_source(0,0,1,0,0);
    observe_source(24000,0,0,0,0);
    if(PV_MODE) {
        assert(pv48.target==19200 && !pv48.block);
        for(int j=0;j<100;j++) demand42(19200,42000,60,1000);
        assert(loop42.reason==PV_VOLTAGE && loop42.ref_ma==100);
        for(int j=0;j<100;j++) demand42(18100,42000,60,1000);
        assert(loop42.ref_ma<100);
        loop42.reason=PV_VOLTAGE;
        observe_source(19200,300,0,1,0);
        assert(pv48.target==19700);
        observe_source(19700,250,0,1,0);
        assert(pv48.dir==-1);
        unsigned inputs[]={399,400,401,500,1500,3000};
        for(unsigned i=0;i<6;i++) {
            reset42();
            unsigned pv=pv48.target;
            demand42(pv,42000,62,1000);
            observe_source(pv,inputs[i],0,1,0);
            assert(pv48.state==1 && !pv48.block);
            demand42(pv48.target,42000,62,1000);
            assert(loop42.ref_ma==100 && loop42.reason==PV_VOLTAGE);
        }
        observe_source(18000,0,0,1,0);
        demand42(pv48.target,42000,62,1000);
        assert(loop42.ref_ma==50 && loop42.reason==SENSOR_LIMIT);
        observe_source(15000,500,0,1,0);assert(pv48.state==3);
        observe_source(18000,300,0,1,1);assert(!demand42(18000,42000,20,1000));
    } else {
#ifdef BENCH53
        assert(use43(0x5b9b,0x6ba8,0));
        assert(!use43(24000,26999,0) && use43(24000,27000,0));
        assert(use43(24000,26500,1) && !use43(24000,26499,1));
        assert(!use43(24500,27499,0) && use43(24500,27500,0));
        assert(!use43(26000,29000,0));
        handoff43(0x1b032020u,0x6ba8);
        unsigned span=demand42(0x5b9b,0x6ba8,29,1000);
        assert(span>0 && span<=10);
        printf("CAN replay handoff %u ticks\n",span);
#else
#ifdef SOFT54
        assert(use43(0x5b9b,0x6ba8,0));
        for(unsigned vin=10000;vin<=30000;vin+=500) {
            unsigned out=0;
            while(out<40000 && !use43(vin,out,0)) out+=10;
            assert(out>vin && out<vin*112/100 && use43(vin,out-100,1));
            assert(!use43(vin,vin,1) && !use43(vin,0,0));
            handoff43(0x1b032020u,out);
            ramp54(0xffffffffu);
            unsigned w=demand42(vin,out,30,1000);
#if defined(BENCH59) || defined(BENCH60)
            assert(w && w<=available54(vin,out) && w<=13 && loop42.ref_ma==100);
#else
            assert(w && w<=7 && loop42.ref_ma==100);
#endif
            ramp54(0);assert(loop42.ramp_ma==110);
            ramp54(100);assert(loop42.ramp_ma==130);
            assert(!demand42(vin,vin,30,1000) && !loop42.ramp_ma);
        }
#else
        assert(!use43(0x5b9b,0x6ba8,0));
#endif
#endif
        plant(490);plant(1250);
        for(int j=0;j<2000;j++) demand42(24000,43000,54,1000);
#ifdef BENCH64
        assert(loop42.reason==TIMING && loop42.demand==available54(24000,43000)*256);
#else
        assert(loop42.reason==TIMING && loop42.demand==40*256);
#endif
        demand42(24000,43000,54,250);assert(loop42.ref_ma<=500);
    }
    pv48.block=0;
    assert(!demand42(9999,42000,0,1000) && !demand42(30001,42000,0,1000));
    assert(!demand42(24000,RAW_TRIP,0,1000) && !demand42(24000,42000,CC39,1000));
    return 0;
}


