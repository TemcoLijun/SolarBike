/* TIM3 预充、TIM1 连续输出和慢循环中的快速刷新。 */
static uint16_t boost_interval_us(uint32_t bat_mv)
{
    /* V26 settled at 4.48 V with 1.25 kohm at cold start. Raise the
     * request rate as BAT builds up, retaining long off-time near zero.
     * A falling BAT immediately selects the slower band again. */
    if (bat_mv < 2000u) return 1000u;
    if (bat_mv < 3000u) return 500u;
    if (bat_mv < 4000u) return 250u;
    if (bat_mv < 5000u) return 125u;
    return bat_mv < 16000u ? 100u : CONTROL_US;
}
#define TIM3_REG(offset) REG32(0x40000400u + (offset))
#include "../control/packet36.h"
#include "../control/timer37.h"

#include "../control/bridge64.h"
#include "../drive42.h"
/* Cooperative feedback between slow ADC reads and during CAN recovery.
 * Only a complete, fresh PV/BAT/current set may renew the PWM deadline. */
static unsigned update_continuous(unsigned pv,unsigned bat,unsigned counts,unsigned refresh)
{
    if (fault37 || trip42 || !thermal39 || pv48.block) {
        if (live42) inhibit42();
        reset42();
        return 0;
    }
    cv_overvoltage=hold67(cv_overvoltage,bat);
    unsigned span=demand42(pv,bat,counts,
        load.state==DRIVE38 && !load.fold && !cv_overvoltage ? thermal39:0);
    if ((!refresh || live42) && !trip42) {
        unsigned starting=!live42;
        commit42(span);
        if (live42 && span) record68(&window,span,starting);
    }
    return span;
}

static void service44(void)
{
    if (!live42 || trip42 || fault37) return;
    uint16_t left=(uint16_t)(T2_42(0x34)-T2_42(0x24));
    if (left>325u && left<=400u) return;
    unsigned pv=(adc_read(MPPT_V_PV)*82500u+2047u)/4095u;
    unsigned bat=(adc_read(MPPT_V_BAT)*82500u+2047u)/4095u;
    unsigned status=ADC2_REG(0);
    if (!live42 || trip42 || (status&3u)!=2u) return;
    unsigned raw=ADC2_REG(0x4c)&4095u;
    unsigned counts=raw>current_zero ? raw-current_zero : 0;
    if (pv48.block || input39(pv) || !use43(pv,bat,1) || bat>=RAW_TRIP ||
        counts>=CC39 || load.state!=DRIVE38 || load.fold) {
        inhibit42();
        if (bat>=RAW_TRIP) cv_overvoltage=1;
        if (counts>=CC39) seen39=load.fold=1;
        reset42();
        return;
    }
    update_continuous(pv,bat,counts,1);
}

#include "../drivers/startup_pwm.inc"
