#include "charge_guard.h"
#include <assert.h>
#include <stdio.h>

/* Synthetic values exercise boundaries only. No board settings are supplied. */
static const struct charge_policy p = {300, 200, 100, 10};
static const struct mppt_boost_limits limits = {100, 1, 10, 20, 53000};
static const struct charge_input ok = {
    .now_ms=7, .permit_ms=UINT32_MAX-1, .measurement_ms=6,
    .battery_mv=47000, .permitted_ma=100, .battery_ma=10,
    .permit_valid=true, .charge_allowed=true, .measurements_valid=true,
    .temperature_ok=true, .pv_ok=true, .path_ready=true, .hardware_cutoff_ready=true
};
static void off(struct mppt_boost_request r)
{
    assert(!r.pv_high && !r.bat_low && !r.charge_ticks);
}
static unsigned cases;
static void reject(struct charge_input i, enum charge_block why)
{
    struct charge_guard g = {0};
    off(charge_step(&g,&p,&i,&limits,false));
    assert(g.blocked == why);
    for (int phase=0;phase<2;phase++) {
        g=(struct charge_guard){0};
        assert(charge_step(&g,&p,&ok,&limits,false).bat_low);
        if (phase) assert(charge_step(&g,&p,&ok,&limits,true).pv_high);
        off(charge_step(&g,&p,&i,&limits,!phase));
        assert(g.blocked == why && g.boost.phase == MPPT_BOOST_LATCHED);
        off(charge_step(&g,&p,&ok,&limits,false));
        assert(g.blocked == why);
    }
    ++cases;
}
int main(void)
{
    struct charge_guard g = {0};
    struct charge_policy empty = {0};
    off(charge_step(&g,&empty,&ok,&limits,false));
    assert(g.blocked == CHARGE_CONFIG);
    off(charge_step(&g,&p,&ok,&limits,true));
    assert(g.blocked == CHARGE_TIMER);
    struct charge_input i;
#define CHECK(field,value,reason) do {i=ok; i.field=(value); reject(i,reason);} while(0)
    CHECK(permit_valid,false,CHARGE_PERMISSION);
    CHECK(charge_allowed,false,CHARGE_PERMISSION);
    CHECK(permitted_ma,0,CHARGE_PERMISSION);
    CHECK(permit_ms,ok.now_ms-100u,CHARGE_PERMISSION);
    CHECK(measurements_valid,false,CHARGE_STALE);
    CHECK(measurement_ms,ok.now_ms-10u,CHARGE_STALE);
    CHECK(temperature_ok,false,CHARGE_PATH);
    CHECK(pv_ok,false,CHARGE_PATH);
    CHECK(path_ready,false,CHARGE_PATH);
    CHECK(hardware_cutoff_ready,false,CHARGE_PATH);
    CHECK(battery_ma,-1,CHARGE_CURRENT);
    CHECK(battery_ma,100,CHARGE_CURRENT);
    CHECK(battery_mv,35999,CHARGE_RANGE);
    CHECK(battery_mv,52000,CHARGE_COMPLETE);
    CHECK(peak_trip,true,CHARGE_PEAK);
    i=ok; i.permitted_ma=400; i.battery_ma=200; reject(i,CHARGE_CURRENT);
    printf("%u guard scenarios passed at startup and both transitions\n",cases);
}
