#ifndef SOLARBIKE_MPPT_REV2_BOOST_CONTROL_H
#define SOLARBIKE_MPPT_REV2_BOOST_CONTROL_H

#include <stdbool.h>
#include <stdint.h>

enum mppt_boost_phase {
    MPPT_BOOST_OFF,
    MPPT_BOOST_CHARGE,
    MPPT_BOOST_TRANSFER,
    MPPT_BOOST_LATCHED,
};

enum mppt_boost_fault {
    MPPT_BOOST_OVERVOLTAGE = 1u << 0,
    MPPT_BOOST_PEAK_CURRENT = 1u << 1,
    MPPT_BOOST_INTERLOCK = 1u << 2,
    MPPT_BOOST_TIMING = 1u << 3,
};

/* Qualified timing is supplied by the board integration. Values are in timer ticks. */
struct mppt_boost_limits {
    uint16_t period_ticks;
    uint16_t initial_charge_ticks;
    uint16_t max_charge_ticks;
    uint16_t min_transfer_ticks;
    uint32_t overvoltage_mv;
};

struct mppt_boost_control {
    enum mppt_boost_phase phase;
    unsigned fault;
    uint16_t charge_ticks;
    bool requesting_energy;
};

/* Returned switch requests describe topology only. They must be implemented
 * by an interlocked timer and hardware cutoff, independently of CPU timing. */
struct mppt_boost_request {
    bool pv_high;
    bool bat_low;
    uint16_t charge_ticks;
};

struct mppt_boost_request mppt_boost_begin_period(struct mppt_boost_control *control,
    const struct mppt_boost_limits *limits, uint32_t output_mv, bool enabled,
    bool boost_path_ready);
struct mppt_boost_request mppt_boost_end_charge(struct mppt_boost_control *control);
void mppt_boost_trip(struct mppt_boost_control *control, enum mppt_boost_fault reason);

#endif
