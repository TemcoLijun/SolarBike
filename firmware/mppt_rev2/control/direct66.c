/* DC resistor bench. Continuous drive requests only the measured pattern.
 * Electrical limits may shorten it or inhibit the timer. No PI or tracker. */
#include "controller.h"
#ifdef BENCH70
#include "taper70.h"
#endif
enum { TRIP66=(OUTPUT_MA*4095u+6599u)/6600u };
struct regulation loop42;
struct source pv48;

void reset42(void)
{
    loop42.demand=loop42.mode=loop42.reason=0;
    pv48.cap=pv48.ceiling=0;
}
void observe_source(unsigned pv,unsigned ma,unsigned startup,unsigned active,unsigned bad)
{
    (void)startup;
    pv48.ma=ma;
    pv48.power=(pv*ma+500u)/1000u;
    pv48.state=bad ? 5u : active ? 6u:0u;
}

unsigned available54(unsigned pv,unsigned bat)
{
    if (pv<PV_MIN || pv>PV_MAX || bat<=pv || bat>=RAW_TRIP) return 0;
#ifdef BENCH68
    /* Floor once. No rounding up across the 80% boundary. */
    _Static_assert((HIN42-1u)*4u*RAW_TRIP < 0xffffffffu,"timing numerator");
    return (HIN42-1u)*4u*(bat-pv)/(5u*bat);
#else
    return (HIN42-1u)*(bat-pv)/bat*4u/5u;
#endif
}
int use43(unsigned pv,unsigned bat,unsigned active)
{
    return available54(pv,bat)>=(active ? 6u:9u);
}
unsigned demand42(unsigned pv,unsigned bat,unsigned counts,unsigned scale)
{
    unsigned room=available54(pv,bat);
    if (room<6 || !scale || counts>=TRIP66 || bat>=CV_TARGET_MV) {
        reset42();
        return 0;
    }
    /* 45 uH, 3.8 A rise, 1 V allowance. No peak sensor on this board. */
    unsigned budget=1368000u/(pv+1000u);
    unsigned w=MAX_OVER42;
    if (w>budget) w=budget;
    if (w>room) w=room;
    loop42.mode=3;
#ifdef BENCH68
    loop42.reason=w==MAX_OVER42 ? 8u : room==budget ? 10u :
                  w==budget ? 9u : TIMING;
#else
    loop42.reason=w==MAX_OVER42 ? 8u:TIMING;
#endif
    pv48.cap=pv48.ceiling=w;
#ifdef BENCH70
    unsigned request=taper70(bat);
    if (request<w) {
        w=request;
        loop42.reason=TAPER70;
    }
#endif
    loop42.demand=w*256;
    return w;
}

