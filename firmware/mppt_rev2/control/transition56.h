#pragma once
#ifdef BENCH65
#include "transfer65.h"
#endif
/* Qualification belongs to the startup driver, not the resettable PI.
 * Count actual hardware trains, never poll iterations or a stale CAN report. */
struct transition56 {
    unsigned good, waiting, since, failures, last_train, peak;
};
static inline void fallback56(struct transition56 *s,unsigned now)
{
    s->good=s->last_train=0;
    s->since=now;
    s->waiting=1;
    if (s->failures<4) ++s->failures;
}
static inline int qualify56(struct transition56 *s,unsigned now,unsigned pv,
                            unsigned bat,unsigned permit)
{
    unsigned sent=s->last_train;
    s->last_train=0;
    unsigned room=available54(pv,bat);
    if (room>s->peak) s->peak=room;
#ifdef BENCH65
    unsigned delay=s->failures>=4 ? 2000u:100u;
    unsigned required=entry65(pv,s->failures);
#else
    unsigned delay=100u,required=9u+s->failures;
#endif
    if (s->waiting && now-s->since>=delay) s->waiting=0;
    if (!permit || s->waiting || sent<4 || room<required) {
        s->good=0;
        return 0;
    }
    if (s->good<3) ++s->good;
    return s->good>=3;
}
