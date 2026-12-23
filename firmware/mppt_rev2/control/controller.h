#pragma once
#include "config.h"
enum limit_reason { IDLE, VOLTAGE, CURRENT, HEAT, PV_VOLTAGE, SENSOR_LIMIT, TIMING, RAMP };
struct regulation {
    unsigned demand, mode, reason, ref_ma;
    int voltage_i, current_i;
    unsigned established, input_ma, divider;
#ifdef SOFT54
    unsigned ramp_ma, last_ms;
#endif
};
struct source {
    unsigned target, floor, open_mv, power, ma, state, ceiling, cap;
    unsigned block, previous, valid, step, weak;
    int dir;
};
extern struct source pv48;
extern struct regulation loop42;
void observe_source(unsigned pv,unsigned ma,unsigned startup,unsigned active,unsigned bad);
#ifdef BENCH59
extern unsigned cap59;
#endif
void reset42(void);
#ifdef SOFT54
void ramp54(unsigned now);
#ifdef BENCH55
unsigned available54(unsigned pv,unsigned bat);
#endif
#endif
int use43(unsigned pv,unsigned bat,unsigned active);
void handoff43(unsigned previous,unsigned bat);
unsigned demand42(unsigned pv,unsigned bat,unsigned counts,unsigned scale);
