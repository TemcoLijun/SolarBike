#include "cold57.inc"
#include "supervisor57.h"
/* Coupled DC test: the temperature is scripted, the resistor voltage
 * is computed solely from energy delivered by the controller and load. */
static void resistor57(unsigned impaired)
{
    struct supervisor57 s={0};
    double mv=27560.0*CAL_METER/CAL_RAW;
    handoff43(0x1b032020u,27560);
    unsigned scale=1000;
    for(unsigned i=0;i<100000;i++) {
        unsigned ms=i/10;
        int t=ms<3000 ? 362 : ms<6000 ? 650 : 725;
        if(i%5000==0) {
            scale=supervise57(&s,ms,t,(unsigned)mv,1,0,0);
            if (!scale) {
                assert(s.state==COOL_LOW57 && s.stops==1);
                assert(ms==(impaired ? 5000u:8500u));
                assert(!demand42(24000,(unsigned)(mv*CAL_RAW/CAL_METER),60,scale));
                printf("490 ohm %s: pause %u ms, %.0f mV, %.1f C\n",
                       impaired ? "loss stress":"thermal ceiling",ms,mv,t/10.);
                return;
            }
        }
        if (!impaired && ms>=2000 && ms<6000) assert(mv>54300 && mv<54900);
        ramp54(ms);
        double ma=mv/490;
        unsigned raw=(unsigned)(mv*CAL_RAW/CAL_METER);
        unsigned ticks=demand42(24000,raw,(unsigned)(ma*4095/6600+.5),scale);
        assert(ticks<=MAX_OVER42 && loop42.ref_ma<=scale*2);
        double on=ticks*.125e-6;
        double factor=impaired && ms>=1800 ? .18:.8;
        double supply=factor*24000.*24.*on*on*60150/(2*47e-6*(mv/1000-24));
        mv+=(supply-ma)*.5;
        assert(mv>25000 && mv<55000);
    }
    assert(0 && "expected a heat pause");
}
static void test_policy57(void)
{
    struct supervisor57 s={0};
    if (!PV_MODE) { cold57(1,0);
#ifdef BENCH58
        assert(pair58(23551,13418,32,1,1000));
        assert(!pair58(23551,13418,32,0,1000));
        assert(!pair58(23551,13418,32,1,999));
        assert(!pair58(23551,12499,32,1,1000));
        assert(!pair58(23551,14000,32,1,1000));
        assert(!pair58(24501,13418,32,1,1000));
        assert(!pair58(23551,13418,31,1,1000));
        cold57(0,1); cold57(1,1);
#else
        cold57(0,0);
#endif
        resistor57(0); resistor57(1); }
    assert(curve57(500)==1000 && curve57(550)==750 && curve57(600)==500);
    assert(curve57(650)==250 && curve57(700)==100 && curve57(725)==50);
    for(int t=0;t<800;t++) assert(curve57(t+1)<=curve57(t));
    /* Earlier bench result: at 36.2 C timing saturation is not heat. */
    for(unsigned ms=0;ms<=20000;ms+=500)
        assert(supervise57(&s,ms,362,43690,1,0,0)==1000 && s.state==LOW_COLD57);
    assert(supervise57(&s,20500,620,43000,0,0,0)==400 && s.state==REDUCED57);
    assert(supervise57(&s,21000,620,43000,1,0,0)==400 && s.state==LOW_HOT57);
    assert(supervise57(&s,22500,620,54600,1,0,0)==400 && !s.low);
    assert(supervise57(&s,23000,620,43000,1,0,0)==400);
    assert(supervise57(&s,24999,620,43000,1,0,0)==400);
    assert(!supervise57(&s,25000,620,43000,1,0,0));
    assert(s.pause==COOL_LOW57 && s.stops==1 && s.stop_mv==43000);
    assert(!supervise57(&s,30000,450,0,0,1,0));
    assert(!supervise57(&s,34500,451,0,0,1,0));
    assert(!supervise57(&s,35000,450,0,0,1,0));
    assert(!supervise57(&s,39999,440,0,0,1,0));
    assert(!supervise57(&s,40000,440,5000,0,0,0));
    assert(supervise57(&s,40500,440,0,0,1,0)==1000 && s.starts==1 && !s.pause);
    assert(!supervise57(&s,41000,750,54600,1,0,0) && s.pause==COOL_MAX57);
    assert(!supervise57(&s,42000,250,0,0,1,1));
    assert(!supervise57(&s,95000,250,0,0,1,0) && s.state==FAULT57);
    s=(struct supervisor57){0};
    assert(supervise57(&s,0xfffffc18u,520,45000,1,0,0)>0);
    assert(!supervise57(&s,1000,520,45000,1,0,0) && s.stops==1);
    reset42();
    if (PV_MODE) observe_source(24000,0,1,0,0);
    loop42.demand=loop42.current_i=30*256;
    loop42.ramp_ma=loop42.input_ma=OUTPUT_MA;
    unsigned w=demand42(24000,44000,620,curve57(650));
    assert(w<=15 && loop42.ref_ma<=500);
    assert(!demand42(24000,44000,62,0) && !loop42.demand && !loop42.current_i);
    reset42();
    pv48=(struct source){.dir=1,.step=MPPT_MAX_STEP};
    puts("thermal policy, intermittent sag, restart, fault, timer wrap, current priority OK");
}
