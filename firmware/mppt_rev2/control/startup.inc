static uint32_t feedback_report[2], feedback_ms, density, residue;
static int integral;
static unsigned width_steps;
#include "duty37.h"

/* PI output is a fraction of eligible pulse slots, never gate duty.
 * Keep the per-sample voltage guard independent of the 1 ms PI update. */
static int feedback_drive(unsigned mv, unsigned now, unsigned limited)
{
    if (mv >= RAW_TRIP) cv_overvoltage = 1u;
    if (mv <= CV_RESUME_MV) cv_overvoltage = 0u;
    if (limited || cv_overvoltage) {
        duty_update37(mv,1);
        integral = 0;
        density = residue = width_steps = 0u;
        return 0;
    }
    if (now != feedback_ms) {
        feedback_ms = now;
        duty_update37(mv,width_steps<150u);
        int error = (int)CV_REF - (int)mv;
        /* 10 steps per timer tick. Increase only with persistent error
         * and fully occupied slots. Release faster on approach to CV. */
        if (error > 300 && density == DUTY_ONE) {
            if (width_steps < 150u) ++width_steps;
        } else if (error <= 100 || density < DUTY_ONE / 2u) {
            width_steps = width_steps > 4u ? width_steps - 4u : 0u;
        }
        int p = error * 128;
        int demand = p + integral;
        if ((error > 0 && demand < (int)DUTY_ONE) || (error < 0 && demand > 0)) {
            integral += error * 4;
            if (integral < 0) integral = 0;
            if (integral > (int)DUTY_ONE) integral = DUTY_ONE;
        }
        demand = p + integral;
        density = demand <= 0 ? 0u : demand >= (int)DUTY_ONE ? DUTY_ONE : (unsigned)demand;
    }
    if (mv >= CV_TARGET_MV) return 0;
    if (density == DUTY_ONE) return 1;
    residue += density;
    if (residue < DUTY_ONE) return 0;
    residue -= DUTY_ONE;
    return 1;
}
_Static_assert(CV_RESUME_MV < CV_TARGET_MV, "Invalid CV band");
_Static_assert(CV_TARGET_MV + 250u <= RAW_TRIP, "Insufficient trip margin");
static uint32_t cal_report[2];
static unsigned calibrated_mv(unsigned raw)
{
    if (raw > 65535u) raw = 65535u;
    return (raw * CAL_METER + CAL_RAW / 2u) / CAL_RAW;
}
/* Fixed board configuration, independent of measured output current. */
enum { L2_ISAT_CONFIG_MA = 3800u };
/* Diagnostic estimate at the PV window endpoint, not a control threshold. */
enum { RISE_BUDGET_MA = ((TOP37+PREFIX37)*31000u+359u)/360u, CV_MAX_TICKS = 32u };
static uint32_t cv_status;
static unsigned cv_ticks = 17u, cv_limited;
_Static_assert(24750u * CV_MAX_TICKS <= RISE_BUDGET_MA * 360u, "Rise budget exceeded");
static void cv_select(unsigned valid)
{
    cv_ticks = valid && !cv_limited ? CV_MAX_TICKS : 17u;
    cv_limited = 0u;
    cv_status = cv_ticks | (!valid << 17) | (cv_overvoltage << 18);
}
static uint32_t cv_report[2];
/* Eight consecutive active half-second windows. Zero until complete. */
static void cv_record(unsigned active, unsigned mv, unsigned lo, unsigned hi, unsigned held)
{
    static unsigned count, sum, minimum, maximum, skipped;
    if (!active || hi > CV_TARGET_MV + 1000u || mv > CV_TARGET_MV + 1000u || lo > hi) {
        count = cv_report[0] = cv_report[1] = 0u;
        return;
    }
    if (!count) {
        minimum = lo;
        maximum = hi;
        sum = skipped = 0u;
    }
    if (lo < minimum) minimum = lo;
    if (hi > maximum) maximum = hi;
    sum += mv;
    skipped += held;
    if (++count == 8u) {
        cv_report[0] = minimum | (maximum << 16);
        cv_report[1] = ((sum + 4u) / 8u) | ((skipped > 65535u ? 65535u : skipped) << 16);
        count = 0u;
    }
}
static unsigned repeat_report, held_samples;
static unsigned low_mv = 65535u, high_mv, range_report;
static uint32_t limit_report[2];
static unsigned limit_mv, limit_ticks, limit_ma, limit_max_ma;

/* Model only: 45 uH, 1 V allowance, 8 ticks/us. Not a peak-current trip. */
static unsigned limit_request(unsigned mv, unsigned bat)
{
    if (input39(mv)) return 0u;
    /* Only allow the V10/V11 width inside the nominal bench window.
     * 24750 mV * 17 / 360 <= 1169 mA modeled rise. */
    unsigned ticks = mv <= 23750u ? 16u : (mv <= 25400u ? 15u : 14u);
    /* Retain the PV, thermal and current constraints on every request. */
    if (bat < CV_TARGET_MV) {
        unsigned allowed = 17u + width_steps / 10u;
        /* Keep discharge margin on a falling output and near startup. */
        unsigned recovery = recovery38(bat);
        if (allowed > recovery) allowed = recovery;
        if (allowed > CV_MAX_TICKS) allowed = CV_MAX_TICKS;
        ticks = cv_limited ? 17u : (allowed < cv_ticks ? allowed : cv_ticks);
    }
    if (mv == limit_mv && ticks == limit_ticks) return ticks;
    limit_mv = mv;
    limit_ticks = ticks;
    limit_ma = ((mv + 1000u) * ticks + 359u) / 360u;
    return ticks;
}

