#include "boost_control.h"

enum {
    BOOST_TARGET_MV = 52000u,
    BOOST_RESUME_MV = 51700u,
};

void mppt_boost_trip(struct mppt_boost_control *control, enum mppt_boost_fault reason)
{
    if (control->fault == 0u) {
        control->fault = reason;
    }
    control->phase = MPPT_BOOST_LATCHED;
    control->requesting_energy = false;
    control->charge_ticks = 0u;
}

struct mppt_boost_request mppt_boost_begin_period(struct mppt_boost_control *control,
    const struct mppt_boost_limits *limits, uint32_t output_mv, bool enabled,
    bool boost_path_ready)
{
    const struct mppt_boost_request off = {0};
    if (control->phase == MPPT_BOOST_LATCHED) {
        return off;
    }
    if (limits->overvoltage_mv <= BOOST_TARGET_MV ||
        limits->initial_charge_ticks == 0u ||
        limits->initial_charge_ticks > limits->max_charge_ticks ||
        limits->min_transfer_ticks == 0u ||
        (uint32_t)limits->max_charge_ticks + limits->min_transfer_ticks > limits->period_ticks ||
        control->phase == MPPT_BOOST_CHARGE) {
        mppt_boost_trip(control, MPPT_BOOST_TIMING);
        return off;
    }
    if (output_mv >= limits->overvoltage_mv) {
        mppt_boost_trip(control, MPPT_BOOST_OVERVOLTAGE);
        return off;
    }
    if (enabled && !boost_path_ready && control->phase == MPPT_BOOST_TRANSFER) {
        mppt_boost_trip(control, MPPT_BOOST_INTERLOCK);
        return off;
    }
    control->phase = MPPT_BOOST_OFF;
    if (!enabled || !boost_path_ready || output_mv >= BOOST_TARGET_MV) {
        control->requesting_energy = false;
        control->charge_ticks = 0u;
        return off;
    }
    if (output_mv <= BOOST_RESUME_MV) {
        control->requesting_energy = true;
    }
    if (!control->requesting_energy) {
        return off;
    }
    if (control->charge_ticks == 0u) {
        control->charge_ticks = limits->initial_charge_ticks;
    } else if (control->charge_ticks < limits->max_charge_ticks) {
        ++control->charge_ticks;
    }
    control->phase = MPPT_BOOST_CHARGE;
    return (struct mppt_boost_request){
        .pv_high = true,
        .bat_low = true,
        .charge_ticks = control->charge_ticks,
    };
}

struct mppt_boost_request mppt_boost_end_charge(struct mppt_boost_control *control)
{
    if (control->phase != MPPT_BOOST_CHARGE) {
        return (struct mppt_boost_request){0};
    }
    control->phase = MPPT_BOOST_TRANSFER;
    /* Asynchronous transfer through the BAT high-side body diode. */
    return (struct mppt_boost_request){.pv_high = true};
}
