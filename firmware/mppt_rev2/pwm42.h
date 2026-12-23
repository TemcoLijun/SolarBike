#ifndef PWM42_H
#define PWM42_H
/* 8 MHz, 133 ticks. U8 HIN [0,121), U9 LIN [121-overlap,133).
 * Both outputs are active high, on opposite legs. */
enum { PERIOD42=133, HIN42=121, TAIL42=12, MAX_OVER42=68 };
struct controller42 { int v_i, i_i; unsigned demand, mode; };
#ifdef MPPT_BENCH50
static unsigned established50;
#endif
static struct controller42 loop42;
#ifdef MPPT_BENCH44
#define STOP42 RAW_TRIP
static int remainder44;
#else
#define STOP42 CV_TARGET_MV
#endif

static int clip42(int v,int hi) { return v<0 ? 0 : v>hi ? hi : v; }
static void reset42(void)
{
#ifdef MPPT_BENCH50
    established50=0;
#endif
    loop42.v_i=loop42.i_i=0;
    loop42.demand=loop42.mode=0;
#ifdef MPPT_BENCH44
    remainder44=0;
#endif
}

#ifdef MPPT_BENCH43
/* Retain the boost path across ripple. Never cross into buck operation. */
static int use43(unsigned pv,unsigned bat,unsigned active)
{
    return active ? bat>=26500u && bat>=pv+2500u :
                    bat>=28000u && bat>=pv+4000u;
}
static void handoff43(unsigned previous,unsigned bat)
{
    /* Seed only on transition from an energized startup packet. The
     * voltage ratio, temperature and CC bounds still apply immediately. */
    if (bat<CV_REF-1000u && !(previous&BIT(31)) && (previous>>24)) {
        unsigned ticks=((previous>>8)&255u)/3u;
        loop42.demand=(ticks>10 ? 10 : ticks)*256u;
    }
}
#endif
/* Two tracking PI regulators, Q8 timer ticks. The lower demand wins.
 * Track the delivered output to avoid winding up the inactive loop.
 * ADC2 counts are relative to the power-up zero, CC39 = 2 A nominal. */
static unsigned demand42(unsigned pv,unsigned bat,unsigned counts,unsigned scale)
{
    if (input39(pv) ||
#ifdef MPPT_BENCH43
        !use43(pv,bat,1) ||
#else
        bat<pv+4000u ||
#endif
        bat>=STOP42 ||
        counts>=CC39 || !scale) {
        reset42();
        return 0;
    }
    /* During transfer only HIN remains on. Reserve sufficient transfer
     * time for the measured voltage ratio, including at low BAT. */
    unsigned span=HIN42*(bat-pv)/bat;
#ifdef MPPT_BENCH45
    /* Leave 20% of the ideal transfer interval unused for commutation
     * uncertainty. Use the same input-dependent budget in startup. */
    span=span*4u/5u;
#ifdef MPPT_BENCH47
    /* Continuous drive only. Bound commanded volt-seconds and keep
     * the transfer-time constraint above. No measured peak feedback. */
#ifdef MPPT_BENCH49
    /* Extend only after boost handoff and only with BAT headroom.
     * 36 ticks at 40 V, up to 40 at 44 V. Retain ratio, volt-second,
     * current, temperature, deadline and overvoltage constraints. */
    unsigned extra=bat>40000u ? (bat-40000u)/1000u : 0;
    if (extra>4u) extra=4u;
#ifdef MPPT_BENCH50
    /* Keep the existing upper budget across a moderate dip, without
     * bypassing transfer ratio, PV, current, temperature or trip limits. */
    if (bat>=44000u) established50=1;
    if (bat<40000u) established50=0;
    if (established50) extra=4;
#endif
    unsigned budget=(900000u+extra*25000u)/(pv+1000u);
    if (budget>36u+extra) budget=36u+extra;
#else
    unsigned budget=900000u/(pv+1000u);
    if (budget>36u) budget=36u;
#endif
    if (span>budget) span=budget;
#else
    if (span>budget45(pv)) span=budget45(pv);
#endif
#endif
#ifdef MPPT_BENCH48
    span=pvbound48(pv,span);
#endif
    if (span>MAX_OVER42) span=MAX_OVER42;
#ifdef MPPT_BENCH47
    int hi=(int)(span*256u);
    int ev=(int)CV_REF-(int)bat;
    int ei=(int)limit47(scale)-(int)counts;
#else
    int hi=(int)(span*256u*scale/1000u);
    int ev=(int)CV_REF-(int)bat;
    int ei=CC39-(int)counts;
#endif
#ifdef MPPT_BENCH44
    /* Brake before the target. Do not lose the equilibrium duty at CV.
     * Track fractional integration errors below one ADC step. */
    int vp=2*ev, ip=ei*16;
    if (ev < -100) vp+=(ev+100)*12;
    int sum=remainder44+ev;
    int vi=clip42(loop42.v_i+sum/128,hi);
    remainder44=sum%128;
#else
    int vp=ev/2, ip=ei*16;
    int vi=clip42(loop42.v_i+ev/32,hi);
#endif
    int ii=clip42(loop42.i_i+ei/2,hi);
    int v=vi+vp, i=ii+ip;
    int out=clip42(v<i?v:i,hi);
    int slew=(int)loop42.demand+32;
    if (out>slew) out=slew;
#ifdef MPPT_BENCH44
    if (ev>0 && v>out) vi=loop42.v_i;
    loop42.v_i=clip42(vi,hi);
#else
    loop42.v_i=clip42(vi,out+256);
#endif
    /* Keep one tick of headroom while CV owns the actuator. This lets
     * the current regulator take over before the ADC watchdog fires. */
    loop42.i_i=i>out ? clip42(ii,out>256 ? out-256 : 0) : ii;
    loop42.mode=i<v ? 2u : 1u;
    loop42.demand=(unsigned)out;
    return (unsigned)out>>8;
}
#endif
