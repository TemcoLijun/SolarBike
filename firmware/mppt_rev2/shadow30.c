#include "shadow30.h"

/* A deterministic plant for software regression. Synthetic limits and
 * timing are deliberately isolated from any physical gate enable. */
void shadow30_tick(struct shadow30 *m)
{
    static const struct config30 sim = {
        .safety={2500,2500,100,5}, .cc_ma=2100, .cv_mv=51900,
        .pv_limit_ma=4800, .pv_floor_mv=22000, .half_period=160,
        .blank=8, .refresh=12, .min_transfer=25, .max_charge=110
    };
    if (m->steps >= 12001u) return;
    unsigned t=m->steps++;
    /* Accelerated open-circuit voltage ramp, 0.2 ohm series resistance.
     * Current response is an abstract first-order actuator, not a MOS model. */
    m->current=(7u*m->current + 25u*m->plan.bat_end + 4u)/8u;
    unsigned base = t < 5000u ? 47000u : t < 9500u ? 47000u + (t-5000u)*16u/15u : 51800u;
    m->voltage=base + m->current/5u;
    m->pv_current=(m->voltage*m->current)/21600u;
    struct sample30 s={
        .pack={.now_ms=t,.permit_ms=t,.measurement_ms=t,.battery_mv=m->voltage,
            .permitted_ma=2500,.battery_ma=(int)m->current,.permit_valid=true,
            .charge_allowed=t<12000u,.measurements_valid=true,.temperature_ok=true,
            .pv_ok=true,.path_ready=true,.hardware_cutoff_ready=true},
        .pv_mv=24000,.pv_ma=m->pv_current
    };
    if (t>=3000u && t<4000u) s.pv_ma+=700u;
    m->plan=charger30_update(&m->control,&sim,&s);
    m->seen |= 1u << m->plan.mode;
}
