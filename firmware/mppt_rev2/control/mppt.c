#include "controller.h"
struct source pv48={.dir=1,.step=MPPT_MAX_STEP};
/* 500 ms supervision. Only perturb the voltage reference when the last
 * point was reachable. Never write timer or PWM state here. */
void observe_source(unsigned pv,unsigned ma,unsigned startup,unsigned active,unsigned bad)
{
    struct source *p=&pv48;
    p->ma=ma;
    p->power=(pv*ma+500u)/1000u;
    p->block=0;
    if (!PV_MODE) {
        p->state=active ? (loop42.reason==TIMING ? 7 : 6) : 0;
        return;
    }
    if ((startup || !p->target) && !bad && pv>=PV_MIN+1000 && pv<=PV_MAX) {
        p->open_mv=pv;
        p->floor=pv*65/100;
        if (p->floor<PV_MIN+INPUT_RESERVE_MV) p->floor=PV_MIN+INPUT_RESERVE_MV;
        p->target=pv*80/100;
        if (p->target<p->floor) p->target=p->floor;
    }
    if (!p->target || bad || pv<PV_MIN || pv>PV_MAX) {
        p->state=5;p->block=1;p->valid=0;return;
    }
    if (!active) { p->valid=0;p->state=0;return; }
    if (ma<3) {
        p->valid=0;p->state=5;return;
    }
    if (pv<p->floor) {
        p->valid=0;p->state=3;return;
    }
    int error=(int)pv-(int)p->target;
    if (error>500 || error< -500 || loop42.reason!=PV_VOLTAGE) {
        p->valid=0;p->state=2;
        /* Allow reference to follow a declining open-circuit voltage. */
        if (error< -500 && ++p->weak>=3) {
            p->weak=0;
            p->target=p->target>p->floor+250 ? p->target-250:p->floor;
        } else if (error>=-500) p->weak=0;
        if (error>1000 && pv>p->open_mv) p->open_mv=pv;
        return;
    }
    p->weak=0;
    if (p->valid) {
        int diff=(int)p->power-(int)p->previous;
        int band=(int)p->previous/200+15;
        if (diff< -band) p->dir=-p->dir;
        if (diff>4*band || diff< -4*band) p->step=MPPT_MAX_STEP;
        else if (p->step>MPPT_MIN_STEP) p->step-=100;
    }
    p->previous=p->power;p->valid=1;p->state=1;
    int next=(int)p->target+p->dir*(int)p->step;
    if (next>(int)p->open_mv-200) { next=p->open_mv-200;p->dir=-1; }
    if (next<(int)p->floor) { next=p->floor;p->dir=1; }
    p->target=(unsigned)next;
}
