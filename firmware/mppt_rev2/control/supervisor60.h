#pragma once
#include "supervisor57.h"

/* DC resistor bench. No probing during a pause. A second cool sample
 * confirms normal restart. Preserve the full hold after a 75 C event. */
static inline unsigned supervise60(struct supervisor57 *s,unsigned now,int t,
        unsigned mv,unsigned driving,unsigned restart_ok,unsigned fault)
{
    if (fault || s->state==FAULT57) {
        s->state=FAULT57;
        return 0;
    }
#ifdef BENCH61
    const int stop=HOT_STOP, resume=HOT_RESUME;
#else
    const int stop=DERATE57+1, resume=REARM57;
#endif
    if (t>=stop) {
        if (!s->pause) {
            s->stop_mv=mv;
            ++s->stops;
            s->pause=COOL_LOW57;
        }
        if (t>=HOT_STOP) s->pause=COOL_MAX57;
        s->cooling=0;
        s->state=s->last_reason=s->pause;
        return 0;
    }
    if (s->pause) {
        if (t>resume || !restart_ok) {
            s->cooling=0;
            s->state=s->pause;
            return 0;
        }
        if (!s->cooling) { s->cooling=1; s->since_cool=now; }
        s->state=WAIT_RESTART57;
        unsigned hold=s->pause==COOL_MAX57 ? RECOVER_MS57:500u;
        if (now-s->since_cool<hold) return 0;
        ++s->starts;
        s->pause=s->cooling=0;
    }
    s->state=driving && mv<METER_GOAL44-LOW_MARGIN57 ? LOW_COLD57:NORMAL57;
    return 1000;
}
