/* DC only. Reserve 1 V on each rail and 20% of the 133-tick period.
 * Two equal shots, no prefix. No chaining before the next full poll. */
static inline unsigned pair58(unsigned pv,unsigned bat,unsigned ticks,
                              unsigned ready,unsigned scale)
{
    if (!ready || scale!=1000 || ticks!=32 || pv<22500 || pv>24500 ||
        bat<12500 || bat>=GROUP_MIN38) return 0;
    unsigned off=PERIOD37*4/5-ticks;
    return ticks*(pv+1000u)<=off*(bat-1000u);
}
