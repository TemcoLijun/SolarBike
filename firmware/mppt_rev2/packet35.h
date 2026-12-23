#ifndef PACKET35_H
#define PACKET35_H
/* 8 MHz TIM3. Both outputs are PWM2, inactive at CNT=0.
 * No second pulse until the preceding one has ended. */
struct packet35 { unsigned count, lead; };
static inline struct packet35 plan35(unsigned pv, unsigned bat, unsigned ticks,
                                    unsigned ready, unsigned current)
{
    struct packet35 p = {1,0};
#ifdef MPPT_BENCH37
    const unsigned stop = CV_REF-100u;
#else
    const unsigned stop = 52900;
#endif
#ifdef MPPT_BENCH39
    if (!ready || input39(pv) || bat < 28000 || bat < pv+4000u || bat >= stop ||
#else
    if (!ready || pv < 23000 || pv > 23750 || bat < 28000 || bat >= stop ||
#endif
#ifdef MPPT_BENCH38
        current >= FOLDBACK38 || ticks < 18 || ticks > 32) return p;
#else
        current >= 62 || ticks < 18 || ticks > 32) return p;
#endif
    /* Above PV, the output diode blocks during the U8-only prefix.
     * Limit the complete U8 command to the previous 32-tick envelope. */
    p.lead = 2;
    p.count = bat >= 51500 ? 2 : bat >= 49000 ? 3 : 4;
    return p;
}
#endif
