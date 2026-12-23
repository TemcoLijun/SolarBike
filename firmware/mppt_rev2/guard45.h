#ifndef GUARD45_H
#define GUARD45_H
/* Resistance bench only. Command constraints are not a hardware trip. */
static inline unsigned budget45(unsigned pv)
{
    unsigned n=800000u/(pv+1000u);
    return n>32u ? 32u : n;
}
struct guard45 {
    unsigned low_since, low_active, established, falling;
    unsigned ov_start, ov_events, ov_high;
    unsigned code, pv, bat, raw, overlap;
};
enum { DEADLINE45=1, BOOT45=2, STALLED45=3, COLLAPSE45=4, REPEAT_OV45=5 };
/* ADC watchdog can remain asserted for several samples. Count edges only.
 * Capture the first latched condition, not the discharged output later. */
static inline unsigned watch45(struct guard45 *g,unsigned now,unsigned pv,
        unsigned bat,unsigned raw,unsigned overlap,unsigned trip,unsigned drive)
{
    if (g->code) return g->code;
    unsigned reason=0;
    if (trip&4u) reason=DEADLINE45;
    else if (trip&8u) reason=BOOT45;
    else if (input39(pv) || !drive) {
        g->low_active=g->established=g->falling=0;
    } else {
        if (bat>=4000u) g->low_active=0;
        else if (!g->low_active) { g->low_since=now; g->low_active=1; }
        else if (now-g->low_since>=1000u) reason=STALLED45;
        if (bat>=42000u) g->established=1;
        if (g->established && bat<30000u) {
            if (++g->falling>=3u) reason=COLLAPSE45;
        } else g->falling=0;
    }
#ifdef MPPT_BENCH47
    if ((trip&1u) || bat>=RAW_TRIP) {
#else
    if ((trip&1u) || bat>=53700u) {
#endif
        if (!g->ov_high) {
            if (!g->ov_events || now-g->ov_start>=1000u) {
                g->ov_start=now; g->ov_events=0;
            }
            if (++g->ov_events>=3u && !reason) reason=REPEAT_OV45;
        }
        g->ov_high=1;
#ifdef MPPT_BENCH47
    } else if (bat<=CV_RESUME_MV) g->ov_high=0;
#else
    } else if (bat<=53300u) g->ov_high=0;
#endif
    if (reason) {
        g->code=reason; g->pv=pv; g->bat=bat;
        g->raw=raw; g->overlap=overlap;
    }
    return reason;
}
#endif
