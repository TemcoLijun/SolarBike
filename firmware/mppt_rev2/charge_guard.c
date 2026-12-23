#include "charge_guard.h"

/* Project supplemental charging window, not the bench voltage calibration. */
static enum charge_block check(const struct charge_policy *p, const struct charge_input *i)
{
    if (i->peak_trip) return CHARGE_PEAK;
    if (!p->pack_limit_ma || !p->board_limit_ma || !p->permit_timeout_ms ||
        !p->measurement_timeout_ms || p->permit_timeout_ms > INT32_MAX ||
        p->measurement_timeout_ms > INT32_MAX) return CHARGE_CONFIG;
    if (!i->permit_valid || !i->charge_allowed || !i->permitted_ma ||
        i->now_ms - i->permit_ms >= p->permit_timeout_ms) return CHARGE_PERMISSION;
    if (!i->measurements_valid ||
        i->now_ms - i->measurement_ms >= p->measurement_timeout_ms) return CHARGE_STALE;
    if (!i->temperature_ok || !i->pv_ok || !i->path_ready ||
        !i->hardware_cutoff_ready) return CHARGE_PATH;
    if (i->battery_ma < 0 || (uint32_t)i->battery_ma >= p->pack_limit_ma ||
        (uint32_t)i->battery_ma >= p->board_limit_ma ||
        (uint32_t)i->battery_ma >= i->permitted_ma) return CHARGE_CURRENT;
    if (i->battery_mv < 36000u) return CHARGE_RANGE;
    if (i->battery_mv >= 52000u) return CHARGE_COMPLETE;
    return CHARGE_OK;
}

bool charge_authorize(struct charge_guard *g, const struct charge_policy *p,
                      const struct charge_input *i)
{
    if (g->boost.phase == MPPT_BOOST_LATCHED) return false;
    g->blocked = check(p, i);
    if (g->blocked != CHARGE_OK) {
        if (g->started || g->blocked == CHARGE_PEAK || g->blocked == CHARGE_CURRENT)
            mppt_boost_trip(&g->boost, g->blocked == CHARGE_PEAK ?
                            MPPT_BOOST_PEAK_CURRENT : MPPT_BOOST_INTERLOCK);
        return false;
    }
    return true;
}

struct mppt_boost_request charge_step(struct charge_guard *g,
    const struct charge_policy *p, const struct charge_input *i,
    const struct mppt_boost_limits *limits, bool transfer)
{
    const struct mppt_boost_request off = {0};
    if (!charge_authorize(g,p,i)) return off;
    if (transfer && g->boost.phase != MPPT_BOOST_CHARGE) {
        g->blocked = CHARGE_TIMER;
        mppt_boost_trip(&g->boost, MPPT_BOOST_TIMING);
        return off;
    }
    struct mppt_boost_request r = transfer ? mppt_boost_end_charge(&g->boost) :
        mppt_boost_begin_period(&g->boost, limits, i->battery_mv, true, true);
    if (g->boost.phase == MPPT_BOOST_LATCHED) g->blocked = CHARGE_TIMER;
    if (r.pv_high) g->started = true;
    return r;
}
