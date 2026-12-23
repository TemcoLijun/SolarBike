#pragma once
#define LIMITS39_H
/* PA2, 0.5 V/A nominal. All comparisons are relative to measured zero. */
enum { MA39=OUTPUT_MA, CC39=(MA39*4095u+6599u)/6600u };

#ifndef CONTROL57
static unsigned hot47;
#endif
static unsigned limit47(unsigned scale) { return CC39*scale/1000u; }
static unsigned pv39, thermal39=1000, current39=1000, last39, seen39, diag39[2];
static int hottest39;
static unsigned input39(unsigned mv)
{
    return mv<PV_MIN ? 1u : mv>PV_MAX ? 2u : 0u;
}
/* Permille of 2 A. Hold off from 75 C until cooled to 65 C. */
#ifndef CONTROL57
static unsigned temperature39(int t)
{
    if (t>=HOT_STOP) hot47=1;
    if (t<=HOT_RESUME) hot47=0;
    if (hot47) return 0;
    if (t<=500) return 1000;
    if (t<=650) return 1000-5*(t-500);
    return t>=700 ? 100 : 250-3*(t-650);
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

#include "guard45.h"
static unsigned width39(unsigned pv,unsigned ticks)
{
    if (ticks>budget45(pv)) ticks=budget45(pv);
    return thermal39 ? ticks*current39/1000u : 0;
}
