#pragma once
/* In the short dual-switch packet both sides are off between shots.
 * Only extend trains after verification, with a full-width 24 V request.
 * The timer driver still checks current per conversion and bounds the slice. */
static inline unsigned train_limit65(unsigned pv,unsigned bat,unsigned ticks,
                                     unsigned ready)
{
    return ready && ticks==32 && pv>=22500 && pv<=24500 &&
           bat>=23000 && bat<34000 ? 8u:4u;
}
static inline unsigned entry65(unsigned pv,unsigned failures)
{
    if (pv<22500 || pv>24500) return 9u+failures;
    return 17u+(failures>2 ? 2:failures);
}
