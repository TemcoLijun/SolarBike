#define PACKET35_H
/* 8 MHz TIM3. Both outputs are PWM2, inactive at CNT=0.
 * No second pulse until the preceding one has ended. */
struct packet35 { unsigned count, lead; };
static inline struct packet35 plan35(unsigned pv, unsigned bat, unsigned ticks,
                                    unsigned ready, unsigned current)
{
    struct packet35 p = {1,0};
    const unsigned stop = CV_REF-100u;
#ifdef SOFT54
    /* The continuous controller takes over when transfer time permits.
     * Never add a high-side-only prefix during precharge. */
    (void)pv;(void)bat;(void)ticks;(void)ready;(void)current;(void)stop;
    return p;
#else
    if (!ready || input39(pv) || bat < 28000 || bat < pv+4000u || bat >= stop ||
        current >= FOLDBACK38 || ticks < 18 || ticks > 32) return p;
    /* Above PV, the output diode blocks during the U8-only prefix.
     * Limit the complete U8 command to the previous 32-tick envelope. */
    p.lead = 2;
    p.count = bat >= 51500 ? 2 : bat >= 49000 ? 3 : 4;
    return p;
#endif
}
