#ifndef CHARGER30_H
#define CHARGER30_H
#include "charge_guard.h"

enum mode30 { IDLE30, CC30, CV30, INPUT30, BLOCKED30 };
struct config30 {
    struct charge_policy safety;
    unsigned cc_ma, cv_mv, pv_limit_ma, pv_floor_mv;
    unsigned half_period, blank, refresh, min_transfer, max_charge;
};
struct sample30 {
    struct charge_input pack;
    unsigned pv_mv, pv_ma;
};
struct plan30 {
    unsigned period, refresh_start, pv_end, bat_end, reference_ma;
    enum mode30 mode;
};
struct controller30 {
    struct charge_guard guard;
    int vi, ii;
    unsigned ramp, last_ms, input_cap;
    bool initialized;
};
/* One call per millisecond. All times in the plan are half-cycle ticks. */
struct plan30 charger30_update(struct controller30 *, const struct config30 *,
                               const struct sample30 *);
#endif
