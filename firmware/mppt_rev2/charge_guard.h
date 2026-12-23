#ifndef MPPT_CHARGE_GUARD_H
#define MPPT_CHARGE_GUARD_H

#include "boost_control.h"

/* Offline integration boundary. No GPIO, CAN decoder or default approval.
 * The caller must initialize the guard to zero and enforce trips in hardware. */
struct charge_policy {
    uint32_t pack_limit_ma, board_limit_ma;
    uint32_t permit_timeout_ms, measurement_timeout_ms;
};

struct charge_input {
    uint32_t now_ms, permit_ms, measurement_ms;
    uint32_t battery_mv, permitted_ma;
    int32_t battery_ma; /* positive into the pack */
    bool permit_valid, charge_allowed, measurements_valid;
    bool temperature_ok, pv_ok, path_ready, hardware_cutoff_ready;
    bool peak_trip;
};

enum charge_block {
    CHARGE_OK, CHARGE_CONFIG, CHARGE_PERMISSION, CHARGE_STALE,
    CHARGE_PATH, CHARGE_RANGE, CHARGE_CURRENT, CHARGE_PEAK, CHARGE_COMPLETE,
    CHARGE_TIMER
};

struct charge_guard {
    struct mppt_boost_control boost;
    enum charge_block blocked;
    bool started;
};

/* Shared authorization for both the legacy sequencer and timer planner. */
bool charge_authorize(struct charge_guard *g, const struct charge_policy *p,
                      const struct charge_input *i);

/* Call at period start and again before transfer. Hardware must handle
 * asynchronous shutdown independently of both calls. */
struct mppt_boost_request charge_step(struct charge_guard *guard,
    const struct charge_policy *policy, const struct charge_input *in,
    const struct mppt_boost_limits *limits, bool transfer);
#endif
