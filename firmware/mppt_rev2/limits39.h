#ifndef LIMITS39_H
#define LIMITS39_H
/* PA2, 0.5 V/A nominal. All comparisons are relative to measured zero. */
enum { MA39=2000, CC39=(MA39*4095u+6599u)/6600u };
#ifdef MPPT_BENCH47
#include "target44.h"
static unsigned hot47;
static unsigned limit47(unsigned scale) { return CC39*scale/1000u; }
#endif
static unsigned pv39, thermal39=1000, current39=1000, last39, seen39, diag39[2];
static int hottest39;
static unsigned input39(unsigned mv)
{
    return mv<10000u ? 1u : mv>30000u ? 2u : 0u;
}
#ifdef MPPT_BENCH47
/* Permille of 2 A. Hold off from 75 C until cooled to 65 C. */
static unsigned temperature39(int t)
{
    if (t>=750) hot47=1;
    if (t<=650) hot47=0;
    if (hot47) return 0;
#ifdef MPPT_BENCH51
    /* Resistor bench A/B only. Keep the hot stop and hysteresis above. */
    return 1000;
#else
    if (t<=500) return 1000;
    if (t<=650) return 1000-5*(t-500);
    return t>=700 ? 100 : 250-3*(t-650);
#endif
}
#else
/* Derate pulse energy by shortening on-time 2% per degree above 50 C.
 * Units are permille of pulse width, not calibrated output watts. */
static unsigned temperature39(int deci)
{
    return deci<=500 ? 1000u : deci>=900 ? 200u : 1000u-2u*(unsigned)(deci-500);
}
#endif
static void regulate39(unsigned now, unsigned delta, unsigned event)
{
    if (event || delta>=CC39) seen39=1;
    if (now==last39) return;
    last39=now;
    if (seen39) current39=current39>64 ? current39-32 : 32;
    else if (current39<1000) current39+=current39<=996 ? 4 : 1000-current39;
    seen39=0;
}
#ifdef MPPT_BENCH45
#ifdef MPPT_BENCH48
#include "pv48.h"
#endif
#include "guard45.h"
#endif
static unsigned width39(unsigned pv,unsigned ticks)
{
#ifdef MPPT_BENCH45
    if (ticks>budget45(pv)) ticks=budget45(pv);
#elif defined(MPPT_BENCH40)
    (void)pv;
#else
    /* Preserve the V38 volt-second ceiling at higher input voltage. */
    unsigned cap=990000u/(pv+1000u);
    if (ticks>cap) ticks=cap;
#endif
#ifdef MPPT_BENCH47
    return thermal39 ? ticks*current39/1000u : 0;
#else
    unsigned scale=thermal39<current39 ? thermal39 : current39;
    return ticks*scale/1000u;
#endif
}
#endif
