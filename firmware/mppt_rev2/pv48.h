#ifndef PV48_H
#define PV48_H
/* Direct perturb and observe, 500 ms updates. The fast voltage/current
 * control can always request less. No increase of V47 drive authority. */
enum {OFF48, SEEK48, LIMITED48, SAG48, SOURCE48, INVALID48};
static struct {
    unsigned cap, floor, power, prev, valid, state, ceiling, sag, ma;
    int dir;
} pv48={.cap=16,.dir=1};
#ifdef MPPT_BENCH49
static unsigned open49, stiff49;
enum { CV49=6, SAT49=7 };
#endif
static unsigned pvbound48(unsigned mv,unsigned ceiling)
{
    pv48.ceiling=ceiling;
    if (pv48.floor && mv<pv48.floor) {
        if (!pv48.sag) pv48.cap=pv48.cap>4 ? pv48.cap/2 : 2;
        pv48.sag=1;
        pv48.valid=0;
    }
#ifdef MPPT_BENCH49
    /* High PV voltage means the source is underloaded. Release P&O
     * authority to the fast CV/CC loops. Keep hysteresis on return. */
    if (open49 && !pv48.sag && pv48.state!=INVALID48) {
        if (mv*100u>=open49*94u) stiff49=1;
        if (mv*100u<open49*88u) stiff49=0;
        if (stiff49) {
            pv48.cap=ceiling;
            return ceiling;
        }
    } else stiff49=0;
#endif
    return pv48.cap<ceiling ? pv48.cap : ceiling;
}
static void track48(unsigned mv,unsigned ma,unsigned active,unsigned ticks,
                    unsigned held,unsigned bad)
{
    pv48.ma=ma;
    pv48.power=(mv*ma+500u)/1000u;
    if (!active || input39(mv)) {
        pv48.state=OFF48;
        pv48.valid=pv48.sag=0;
        pv48.dir=1;
        pv48.cap=16;
        return;
    }
    if (pv48.sag || mv<pv48.floor) {
        pv48.state=SAG48;
        pv48.valid=0;
        if (mv>=pv48.floor+400) pv48.sag=0;
        else if (pv48.cap>2) pv48.cap--;
        pv48.dir=1;
        return;
    }
#ifdef MPPT_BENCH49
    if (stiff49 && !bad && ma>=3) {
        pv48.valid=0;
        pv48.state=(!held && ticks>=pv48.ceiling) ? SAT49 : CV49;
        return;
    }
#endif
    if (bad || ma<3) {
        pv48.state=INVALID48;
        pv48.valid=0;
        if (pv48.cap>16) pv48.cap=16;
        return;
    }
    unsigned max=pv48.ceiling;
    if (held || !ticks || max<2 || (ticks<pv48.cap && ticks<max)) {
        pv48.state=LIMITED48;
        pv48.valid=0;
        return;
    }
    if (pv48.cap>max) { pv48.cap=max; pv48.valid=0; }
    unsigned noise=pv48.prev/200u+15u;
    /* Compare against the best point in this direction. A sequence
     * of sub-noise losses must still cause reversal. */
    if (pv48.valid && pv48.power+noise<pv48.prev) {
        pv48.dir=-pv48.dir;
        pv48.prev=pv48.power;
    } else if (!pv48.valid || pv48.power>pv48.prev) pv48.prev=pv48.power;
    pv48.valid=1;
    pv48.state=SEEK48;
    if (pv48.dir>0 && pv48.cap>=max) {
        pv48.state=SOURCE48;
        pv48.dir=-1;
        pv48.prev=pv48.power;
    } else if (pv48.cap<=2) pv48.dir=1;
    if (pv48.dir>0 && pv48.cap<max) ++pv48.cap;
    else if (pv48.dir<0 && pv48.cap>2) --pv48.cap;
}
#endif
