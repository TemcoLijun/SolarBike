#pragma once
#include "config.h"

/* Slow voltage/temperature supervisor. Units: calibrated mV, 0.1 C,
 * ms. No temperature path can write the CV reference or raise duty. */
enum { DERATE57=500, REARM57=450, RECOVER_MS57=5000,
       LOW_MARGIN57=1000, LOW_MS57=2000 };
enum policy_state57 { NORMAL57, REDUCED57, LOW_HOT57, COOL_LOW57, COOL_MAX57,
                      WAIT_RESTART57, LOW_COLD57, FAULT57 };
struct supervisor57 {
    unsigned state, pause, low, since_low, cooling, since_cool;
    unsigned stops, starts, stop_mv, last_reason;
};
static inline unsigned curve57(int t)
{
    if (t<=DERATE57) return 1000;
    if (t<=650) return 1000-5*(t-DERATE57);
    if (t<=700) return 250-3*(t-650);
    if (t>=HOT_STOP) return 0;
    return 2*(HOT_STOP-t);
}
/* A cold sag must not qualify the timer for a hot sag. A failed
 * sensor or a latched drive fault may never be cleared by cooling. */
static inline unsigned supervise57(struct supervisor57 *s, unsigned now, int t,
        unsigned mv, unsigned driving, unsigned restart_ok, unsigned fault)
{
    if (fault || s->state==FAULT57) {
        s->state=FAULT57;
        return 0;
    }
    if (s->pause) {
        if (t>REARM57) {
            s->cooling=0;
            s->state=s->pause;
            return 0;
        }
        if (!s->cooling) { s->cooling=1; s->since_cool=now; }
        s->state=WAIT_RESTART57;
        if (now-s->since_cool<RECOVER_MS57 || !restart_ok) return 0;
        s->pause=s->cooling=0;
        ++s->starts;
    }
    unsigned hot=t>DERATE57;
    unsigned low=driving && mv<METER_GOAL44-LOW_MARGIN57;
    if (t>=HOT_STOP) s->pause=COOL_MAX57;
    else if (low && hot) {
        if (!s->low) { s->low=1; s->since_low=now; }
        if (now-s->since_low>=LOW_MS57) s->pause=COOL_LOW57;
    } else s->low=0;
    if (s->pause) {
        s->low=0;
        ++s->stops;
        s->stop_mv=mv;
        s->state=s->last_reason=s->pause;
        return 0;
    }
    s->state=hot ? (low ? LOW_HOT57:REDUCED57) : (low ? LOW_COLD57:NORMAL57);
    return curve57(t);
}
