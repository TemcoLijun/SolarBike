#pragma once
#include "config.h"
/* Only retain timer ownership. Neither this predicate nor the voltage
 * hold authorizes any pulse. The hard comparator threshold is unchanged. */
enum { HOLD67=CV_TARGET_MV-600u, RELEASE67=HOLD67-300u };
static inline unsigned retain67(unsigned mode,unsigned pv,unsigned bat,
                                unsigned loaded,unsigned trip)
{
    return mode && loaded && pv>=PV_MIN && pv<=PV_MAX && bat>=RAW_TRIP &&
           !(trip & ~1u);
}
static inline unsigned hold67(unsigned held,unsigned bat)
{
    return bat>=HOLD67 || (held && bat>RELEASE67);
}
