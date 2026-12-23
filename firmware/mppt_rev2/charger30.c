#include "charger30.h"

static unsigned smaller(unsigned a, unsigned b) { return a < b ? a : b; }

/* PI with conditional integration. State and output both use 1/1024 units. */
static unsigned pi30(int *state, int error, int kp, int ki, unsigned ceiling)
{
    int top = (int)ceiling * 1024;
    if (*state > top) *state = top;
    int demand = *state + error * kp;
    if ((error > 0 && demand < top) || (error < 0 && demand > 0))
        *state += error * ki;
    if (*state < 0) *state = 0;
    if (*state > top) *state = top;
    demand = *state + error * kp;
    return demand <= 0 ? 0u : demand >= top ? ceiling : (unsigned)demand / 1024u;
}

static struct plan30 blocked(struct controller30 *c, enum charge_block reason)
{
    if (c->guard.boost.phase != MPPT_BOOST_LATCHED) {
        c->guard.blocked = reason;
        if (c->guard.started)
            mppt_boost_trip(&c->guard.boost, MPPT_BOOST_INTERLOCK);
    }
    c->vi = c->ii = 0;
    c->ramp = c->input_cap = 0;
    c->initialized = false;
    return (struct plan30){.mode=BLOCKED30};
}

struct plan30 charger30_update(struct controller30 *c, const struct config30 *p,
                               const struct sample30 *s)
{
    const struct charge_input *i = &s->pack;
    if (!charge_authorize(&c->guard, &p->safety, i)) return blocked(c,c->guard.blocked);
    if (!p->cc_ma || p->cc_ma > 20000u || p->cv_mv <= 36000u || p->cv_mv >= 52000u ||
        !p->pv_limit_ma || p->pv_limit_ma > 20000u || !p->pv_floor_mv ||
        !p->blank || !p->refresh || !p->min_transfer || !p->max_charge ||
        p->half_period > 65535u || p->refresh >= p->half_period ||
        p->blank >= p->half_period || p->min_transfer >= p->half_period ||
        p->max_charge >= p->half_period ||
        p->max_charge + p->min_transfer + p->blank + p->refresh > p->half_period)
        return blocked(c,CHARGE_CONFIG);
    if (!s->pv_mv || s->pv_mv >= i->battery_mv || s->pv_ma > 65535u)
        return blocked(c,CHARGE_RANGE);
    if (c->initialized && i->now_ms - c->last_ms != 1u)
        return blocked(c,CHARGE_TIMER);
    c->initialized = true;
    c->last_ms = i->now_ms;
    /* Leave headroom below each absolute trip threshold. */
    unsigned hard = smaller(i->permitted_ma, smaller(p->safety.pack_limit_ma,
                                                     p->safety.board_limit_ma));
    hard = smaller(hard, 25000u);
    unsigned cc = smaller(p->cc_ma, hard * 9u / 10u);
    if (!cc) return blocked(c,CHARGE_CONFIG);
    c->ramp = smaller(cc, c->ramp + 4u);
    bool reduce = s->pv_ma >= p->pv_limit_ma || s->pv_mv < p->pv_floor_mv;
    c->input_cap = reduce ? (c->input_cap > 16u ? c->input_cap-16u : 0u) :
                            smaller(cc, c->input_cap+5u);
    unsigned cap = smaller(c->ramp, c->input_cap);
    unsigned ref = pi30(&c->vi, (int)p->cv_mv - (int)i->battery_mv, 3072, 160, cap);
    if (i->battery_mv >= p->cv_mv + 50u) ref = 0;
    enum mode30 mode = reduce || cap < c->ramp ? INPUT30 : ref < cap ? CV30 : CC30;
    if (i->battery_mv >= p->cv_mv) mode = CV30;
    unsigned ticks = pi30(&c->ii, (int)ref - i->battery_ma, 4, 1, p->max_charge);
    if (!ref) { c->ii = 0; ticks = 0; }
    if (!ticks) return (struct plan30){.mode=mode,.reference_ma=ref};
    c->guard.started = true;
    /* Center-aligned CH2 encloses CH3. CH1 is on only beyond the
     * blank interval. CH4 stays off; transfer is asynchronous. */
    return (struct plan30){p->half_period, p->half_period-p->refresh,
        p->half_period-p->refresh-p->blank, ticks, ref, mode};
}
