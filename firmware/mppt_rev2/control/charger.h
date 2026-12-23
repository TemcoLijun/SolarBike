#pragma once
#include "config.h"
/* Offline policy only. All parameters require validated pack specifications. */
enum phase { DISABLED, CC, CV, FULL, BLOCKED };
struct pack_spec { unsigned min_mv,rearm_mv,taper_mv,end_ma,max_ma,dwell_ms,timeout_ms; };
struct pack_sample {
    unsigned now,mv,bms_ma,fresh,temperature_ok,hardware_ready,source_limited;
    int ma;
};
struct charger { enum phase state; unsigned start,taper,timing,request_ma; };
static inline void charge_step(struct charger *c,struct pack_spec s,struct pack_sample x)
{
    c->request_ma=0;
    if (c->state==BLOCKED) return;
    if (!s.min_mv || s.min_mv>=s.rearm_mv || s.rearm_mv>=s.taper_mv ||
        s.taper_mv>=METER_GOAL44 || !s.end_ma || s.end_ma>=s.max_ma ||
        s.max_ma>OUTPUT_MA || !s.dwell_ms || s.dwell_ms>=s.timeout_ms ||
        s.timeout_ms>0x7fffffff || !x.fresh || !x.temperature_ok ||
        !x.hardware_ready || !x.bms_ma || x.mv<s.min_mv || x.mv>METER_GOAL44 ||
        x.ma<0 || (unsigned)x.ma>s.max_ma || (unsigned)x.ma>x.bms_ma) {
        c->state=BLOCKED;return;
    }
    if (c->state==FULL && x.mv>s.rearm_mv) return;
    if (c->state==FULL || c->state==DISABLED) {
        c->start=x.now;c->timing=0;
    }
    if (x.now-c->start>=s.timeout_ms) { c->state=BLOCKED;return; }
    c->state=x.mv>=s.taper_mv ? CV:CC;
    if (c->state==CV && !x.source_limited && x.bms_ma>s.end_ma && (unsigned)x.ma<=s.end_ma) {
        if (!c->timing) { c->timing=1;c->taper=x.now; }
        if (x.now-c->taper>=s.dwell_ms) { c->state=FULL;return; }
    } else c->timing=0;
    c->request_ma=x.bms_ma<s.max_ma ? x.bms_ma:s.max_ma;
}
