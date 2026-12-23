/* DC logic regression, variable steps. Assume isolated energy packets
 * during precharge, 76% startup transfer and 200 uF. Hardware train completion
 * is scripted, not a prediction of switching waveforms or source limits. */
#ifdef BENCH58
#include "pair58.h"
#endif
static void cold57(unsigned connected,unsigned enable_pair)
{
    struct load38 l={0};
    struct transition56 tr={0};
    double mv=0;
    unsigned pairs=0, us=0, dt=0, report=0, running=0, start=0, qualified=0;
    reset42();
    feedback_drive(0,0,1);
    feedback_ms=0;
    cv_select(1);
    for(;us<3000000;us+=dt) {
        unsigned ms=us/1000, raw=(unsigned)(mv*CAL_RAW/CAL_METER+.5);
        double ma=connected ? mv/490 : 0;
        unsigned counts=(unsigned)(ma*4095/6600+.5);
        int permit=allow38(&l,ms,raw,counts);
        if (!running) {
            unsigned sent=tr.last_train;
            if (qualify56(&tr,ms,23551,raw,permit && l.state==DRIVE38)) {
                assert(connected && l.result==1 && sent>=4 && mv>23551);
                handoff43(report,raw);
                running=1;
                start=ms;
                printf("DC model handoff at %u ms, %.0f mV\n",ms,mv);
            } else {
                reset42();
                unsigned w=0,n=0;
                /* Approximate 2536 shots/half-second outside the slow bands. */
                dt=raw<2000 ? 1000 : raw<3000 ? 500 : raw<4000 ? 250 : 197;
                if (permit && feedback_drive(raw,ms,0)) {
                    w=limit_request(23551,raw);
                    assert(w && w<=32);
                    n=(w==32 && raw>=GROUP_MIN38 && l.state==DRIVE38) ? 24:1;
                #ifdef BENCH58
                    if (enable_pair && pair58(23551,raw,w,l.state==DRIVE38,1000)) {
                        ++pairs;
                        n=2;
                        dt=265;
                    }
                #endif
                    /* Script normal train completion separately from the pair. */
                    if (n==24) dt=800;
                    tr.last_train=n;
                    report=w|(w<<8)|(n<<16)|(n<<24);
                }
                if (l.state==SETTLE38 || l.state==IDLE38) assert(!n);
                double on=w*.125e-6;
                double square=mv*mv+n*.76*23.551*23.551*on*on*1e6/(47e-6*200e-6);
                if (square>0) {
                    double v=mv+1000;
                    for(unsigned k=0;k<8;k++) v=.5*(v+square/v);
                    mv=v;
                }
                mv-=ma*dt/200.;
            }
        }
        if (running) {
            dt=100;
            assert(permit && use43(23551,raw,1));
            ramp54(ms-start);
            unsigned w=demand42(23551,raw,counts,1000);
            assert(w<=available54(23551,raw) && w<=MAX_OVER42);
            double on=w*.125e-6;
            mv+=(.8*23551.*23.551*on*on*60150/(2*47e-6*(mv/1000-23.551))-ma)*.5;
            if (us>=2800000) {
                assert(mv>54300 && mv<54900);
                ++qualified;
            }
        }
        assert(mv>=0 && mv<55000);
    }
    if (connected && enable_pair) assert(pairs && running && qualified==2000);
    else if (connected) {
        printf("single shot model %.0f mV, no handoff\n",mv);
        assert(!running && l.state==DRIVE38 && mv>13000 && mv<13600);
    }
    else assert(!running && l.state==IDLE38 && l.result==2);
    reset42();
}
