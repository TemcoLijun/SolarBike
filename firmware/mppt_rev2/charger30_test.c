#include "shadow30.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    struct shadow30 m={0};
    unsigned min_cc=99999, max_cc=0, min_cv=99999, max_cv=0, reduced=0;
    for (unsigned t=0;t<=12000;t++) {
        shadow30_tick(&m);
        struct plan30 r=m.plan;
        if (t<12000 && r.mode==BLOCKED30) {
            fprintf(stderr,"early stop at %u ms: %u mV %u mA cause %d\n",
                    t,m.voltage,m.current,m.control.guard.blocked);
            return 1;
        }
        if (r.bat_end) {
            assert(r.bat_end<=110 && r.bat_end+25<=r.pv_end);
            assert(r.pv_end+8<=r.refresh_start && r.refresh_start+12==r.period);
        }
        if (t>=2000 && t<3000) {
            if (m.current<min_cc) min_cc=m.current;
            if (m.current>max_cc) max_cc=m.current;
        }
        if (t>=3200 && t<3950 && r.reference_ma<2000) ++reduced;
        if (t>=11000 && t<12000) {
            if (m.voltage<min_cv) min_cv=m.voltage;
            if (m.voltage>max_cv) max_cv=m.voltage;
        }
    }
    printf("synthetic CC=%u..%u mA, CV=%u..%u mV, input foldback=%u ms, seen=%x, block=%d\n",
           min_cc,max_cc,min_cv,max_cv,reduced,m.seen,m.control.guard.blocked);
    fflush(stdout);
    assert(min_cc>=2070 && max_cc<=2130 && reduced>600);
    assert(min_cv>=51870 && max_cv<=51930);
    assert(m.seen==30 && m.control.guard.blocked==CHARGE_PERMISSION && !m.plan.period);
    const struct config30 config={{2500,2500,100,5},2100,51900,4800,22000,160,8,12,25,110};
    const struct sample30 valid={{.permitted_ma=2500,.battery_mv=48000,.permit_valid=true,
        .charge_allowed=true,.measurements_valid=true,.temperature_ok=true,.pv_ok=true,
        .path_ready=true,.hardware_cutoff_ready=true},24000,10};
    for (unsigned k=0;k<10;k++) {
        struct controller30 c={0};
        struct sample30 s=valid;
        struct config30 p=config;
        for(unsigned n=0;n<100;n++) {
            s.pack.now_ms=s.pack.permit_ms=s.pack.measurement_ms=n;
            charger30_update(&c,&p,&s);
        }
        assert(c.guard.started);
        s.pack.now_ms=100;
        switch(k) {
        case 0: s.pack.peak_trip=true;break;
        case 1: s.pack.battery_ma=-1;break;
        case 2: s.pack.permit_ms=0;break;
        case 3: s.pack.battery_mv=52000;break;
        case 4: p.max_charge=116;break;
        case 5: s.pack.hardware_cutoff_ready=false;break;
        case 6: s.pack.now_ms++;break;
        case 7: s.pack.battery_ma=2500;break;
        case 8: s.pack.temperature_ok=false;break;
        case 9: s.pack.measurement_ms=95;break;
        }
        assert(charger30_update(&c,&p,&s).mode==BLOCKED30);
        assert(c.guard.boost.phase==MPPT_BOOST_LATCHED);
        assert(!charger30_update(&c,&config,&valid).period);
    }
    puts("10 shutdown cases passed");
}
