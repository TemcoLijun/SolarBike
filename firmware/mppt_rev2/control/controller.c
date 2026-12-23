#include "controller.h"
#include "pi.h"
struct regulation loop42;
#ifdef BENCH59
unsigned cap59=40;
#endif
void reset42(void)
{
    loop42=(struct regulation){.input_ma=100};
}
#ifdef SOFT54
/* Use the same 80% transfer-time budget for admission and PWM.
 * No division by zero or unsigned subtraction below the input rail. */
#ifndef BENCH55
static
#endif
unsigned available54(unsigned pv,unsigned bat)
{
    if (pv<PV_MIN || pv>PV_MAX || bat<=pv || bat>=RAW_TRIP) return 0;
    return HIN42*(bat-pv)/bat*4/5;
}
/* Apply a real-time ceiling on requested output current. Limit catch-up
 * after scheduling gaps. Reset on loss of permission or exit from PWM. */
void ramp54(unsigned now)
{
    unsigned dt=now-loop42.last_ms;
    loop42.last_ms=now;
    if (!loop42.ramp_ma) loop42.ramp_ma=100;
    else if (loop42.ramp_ma<OUTPUT_MA)
        loop42.ramp_ma=clamp(loop42.ramp_ma+10*(dt>2 ? 2 : dt),OUTPUT_MA);
}
#endif
int use43(unsigned pv,unsigned bat,unsigned active)
{
#ifdef SOFT54
#ifdef BENCH56
    return available54(pv,bat)>=(active ? 6u : 9u);
#elif defined(BENCH55)
    /* Bench only. Do not round up the allowable overlap. A short
     * initial command must fit the same transfer budget as steady PWM. */
    unsigned room=available54(pv,bat);
    if (active) return room>=3u;
    /* Require at least 100 mV of hysteresis even at low Vin. */
    return room>=4u && available54(pv,bat-100u)>=3u;
#else
    return available54(pv,bat)>=(active ? 6u : 9u);
#endif
#else
    if (active) return bat>=26500 && bat>=pv+2500;
#ifdef BENCH53
    /* V52 packet plateau: PV 23451 mV, BAT 27560 mV raw.
     * Keep at least 500 mV hysteresis on both handoff criteria.
     * Only change entry in the tested 24 V bench region. */
    if (pv>=22500 && pv<=24500)
        return bat>=27000 && bat>=pv+3000;
#endif
    return bat>=28000 && bat>=pv+4000;
#endif
}
void handoff43(unsigned previous,unsigned bat)
{
    reset42();
    if (bat<CV_REF-1000 && !(previous>>31) && (previous>>24)) {
        unsigned ticks=clamp(((previous>>8)&255)/3,10);
#ifdef SOFT54
        if (ticks>7) ticks=7;
#endif
        loop42.current_i=loop42.demand=ticks*256;
    }
}
/* Preserve the V50 hardware envelope, including transfer time. */
static unsigned envelope(unsigned pv,unsigned bat)
{
#ifdef SOFT54
    unsigned ratio=available54(pv,bat);
#else
    unsigned ratio=HIN42*(bat-pv)/bat*4/5;
#endif
    if (bat>=44000) loop42.established=1;
    if (bat<40000) loop42.established=0;
#ifdef BENCH64
    /* Ramp the available ceiling with BAT. Bound modeled current rise
     * at 3.8 A with 45 uH, 1 V input allowance. Not a peak trip. */
    unsigned budget=1368000u/(pv+1000u);
    unsigned ceiling=bat<40000 ? 36u : bat>=44000 ? MAX_OVER42 :
                     36u+(bat-40000u)*(MAX_OVER42-36u)/4000u;
    if (budget>ceiling) budget=ceiling;
#else
    unsigned extra=loop42.established ? 4 : bat>40000 ? (bat-40000)/1000 : 0;
    unsigned budget=(900000+extra*25000)/(pv+1000);
    if (budget>36+extra) budget=36+extra;
#endif
    return budget<ratio ? budget:ratio;
}
/* Both the foreground and ADC interleave use this same control path.
 * PA2 senses average output current, not instantaneous switch current.
 * Voltage PI uses Q12 mA, current PI uses Q8 timer ticks. */
unsigned demand42(unsigned pv,unsigned bat,unsigned counts,unsigned scale)
{
    struct regulation *r=&loop42;
    if (pv<PV_MIN || pv>PV_MAX || !use43(pv,bat,1) || bat>=RAW_TRIP ||
        counts>=(OUTPUT_MA*4095u+6599)/6600 || !scale || pv48.block) {
        reset42();return 0;
    }
    unsigned span=envelope(pv,bat);
#ifdef BENCH59
    if (span>cap59) span=cap59;
#endif
#if defined(BENCH59) || defined(BENCH60)
    /* Only a seeded handoff on a qualified DC train. Bound the first
     * command by the live envelope and the soft-start current limit. */
    if (!r->mode && r->demand==7*256 && r->ramp_ma==100 &&
#ifdef BENCH65
        pv>=22500 && pv<=24500 && bat<34000 && span>=9 &&
#else
        pv>=22500 && pv<=24500 && bat<30000 && span>=9 &&
#endif
        scale==1000 && counts<62) {
#ifdef BENCH65
        unsigned seed=span>20 ? 20:span;
#else
        unsigned seed=span>13 ? 13:span;
#endif
        r->demand=r->current_i=seed*256;
    }
#endif
    pv48.ceiling=pv48.cap=span;
    unsigned limit=OUTPUT_MA*scale/1000;
    unsigned reason=scale<1000 ? HEAT:CURRENT;
    if (PV_MODE) {
        if (!pv48.target) { reset42();return 0; }
        int err=(int)pv-(int)pv48.target;
        if (pv<pv48.floor) r->input_ma=r->input_ma*7/8;
        else if ((++r->divider&7u)==0 && (err>40 || err< -40))
            r->input_ma=clamp((int)r->input_ma+err/50,OUTPUT_MA);
        if (r->input_ma<limit) { limit=r->input_ma;reason=PV_VOLTAGE; }
        if (pv48.state==5 && limit>50) { limit=50;reason=SENSOR_LIMIT; }
    }
#ifdef SOFT54
    unsigned ramp=r->ramp_ma ? r->ramp_ma:100;
    if (ramp<limit) { limit=ramp;reason=RAMP; }
#endif
    int ev=(int)CV_REF-(int)bat;
    unsigned ma=(counts*6600u+2047)/4095;
    int saved=r->voltage_i;
    int v=pi_step(&r->voltage_i,ev/4,ev*512,(int)limit*4096);
    r->ref_ma=(unsigned)v/4096;
    if (r->ref_ma<limit) reason=VOLTAGE;
    int ei=(int)r->ref_ma-(int)ma;
    int hi=(int)span*256;
    int cmd=pi_step(&r->current_i,ei*2,ei*10,hi);
    if (ev<0) cmd=clamp(cmd+ev*5,hi);
#ifdef CONTROL57
    /* A reduced ceiling must take precedence over the previous PI
     * demand. Prevent a positive step above the voltage band too. */
    if (ma>limit || ev< -50) {
        int ceiling=(int)r->demand;
        if (ma>limit) ceiling=(int)(r->demand*limit/ma);
        if (cmd>ceiling) cmd=ceiling;
        if (r->current_i>cmd) r->current_i=cmd;
        if (r->voltage_i>saved) r->voltage_i=saved;
    }
#endif
    if (!limit || !r->ref_ma) { cmd=0;r->current_i=0; }
    if (cmd==hi && ev>0) {
        if (r->voltage_i>saved) r->voltage_i=saved;
        if (ev>250) reason=TIMING;
    }
    if (cmd>(int)r->demand+32) {
#ifdef CONTROL57
        if (r->voltage_i>saved) r->voltage_i=saved;
#endif
        cmd=(int)r->demand+32;reason=RAMP;
        if (r->current_i>cmd) r->current_i=cmd;
    }
    r->mode=r->ref_ma<limit ? 1:2;
    r->reason=reason;
    r->demand=cmd;
    return r->demand>>8;
}

