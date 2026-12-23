#ifdef BENCH58
#include "../control/pair58.h"
#endif
static void boost_timer_init(void)
{
    RCC_APB1ENR |= BIT(1);
    (void)RCC_APB1ENR;
    TIM3_REG(0x00) = BIT(3); /* One pulse, counter stops at zero on overflow. */
    TIM3_REG(0x18) = 7u << 12; /* CH2 PWM2 */
    TIM3_REG(0x1c) = 7u << 4;  /* CH3 PWM2 */
    TIM3_REG(0x38) = 16u;
    TIM3_REG(0x3c) = 16u;
    TIM3_REG(0x2c) = 31u;
    TIM3_REG(0x14) = BIT(0);
    TIM3_REG(0x10) = 0u; /* Discard the initialization update. */
    if (!init37()) return;
    TIM3_REG(0x20) = BIT(4) | BIT(8);
    gpio_mode(mppt_pv_hin, 10u);
    gpio_mode(mppt_bat_lin, 10u);
}

static void collect_timer_update(void)
{
    unsigned count=COUNT37(0x24);
    completed_pulses+=(uint16_t)(count-previous37);
    previous37=count;
}

static int bench_transfer_checked(unsigned pv, unsigned bat)
{
#ifdef CONTROL57
    if (!thermal39 || supervisor.pause || supervisor.state==FAULT57) return 0;
#endif
    if (fault37) return 0;
    if (TIM3_REG(0x00) & BIT(0)) return 0;
    REG32(0x40010810u) = BIT(6);
    uint16_t start = (uint16_t)REG32(0x40000024u);
    collect_timer_update();
    unsigned ticks = limit_request(pv, bat);
    /* 1 MHz TIM2, include one extra tick for quantization. Never wait
     * indefinitely with LIN high. A late refresh skips this request. */
    unsigned budget = 64u;
    uint16_t elapsed;
    do {
        elapsed = (uint16_t)(REG32(0x40000024u) - start);
    } while (elapsed < 21u && --budget);
    REG32(0x40010810u) = BIT(22);
    if (elapsed < 21u || elapsed > 75u || !ticks) return 0;
    unsigned raw35 = ADC2_REG(0x4c) & 4095u;
    unsigned delta35 = raw35 > current_zero ? raw35 - current_zero : 0;
    if (delta35 >= CURRENT_LIMIT_COUNTS) {
        seen39=load.fold=1;
        return 0;
    }
#ifdef CONTROL57
    if (delta35>=limit47(thermal39)) return 0;
#endif
    struct packet35 p = plan35(pv,bat,ticks,
        !cv_limited && cv_ticks == CV_MAX_TICKS && density == DUTY_ONE,delta35);
    if (p.lead && ticks == 32 && bat >= 38000u && bat < 52800u &&
        !cv_limited && density == DUTY_ONE)
        p.count = packet_count36(bat);
    /* Reserve two ticks for the prefix even at full demand. */
    if (ticks + p.lead > 32) ticks = 32 - p.lead;
    unsigned hw37 = ticks+p.lead==32 && bat>=GROUP_MIN38 && bat<CV_REF-100u &&
        !input39(pv) && delta35<CC39 && !cv_limited &&
        density==DUTY_ONE && load.state==DRIVE38;
    if (delta35>=FOLDBACK38) { load.fold=1; return 0; }
#ifdef BENCH58
    unsigned pair=pair58(pv,bat,ticks,!p.lead && !cv_limited &&
        cv_ticks==CV_MAX_TICKS && density==DUTY_ONE && load.state==DRIVE38 &&
        !start56.waiting && !trip42 && !load.fold,thermal39);
    hw37 |= pair;
#endif
    TIM3_REG(8)=hw37 ? 6u : 0u;
    if (hw37) {
        ticks=overlap37(bat);
        if (bat<34000u && ticks>38u) ticks=38u;
        if (!p.lead) ticks=32;
        p.count=MAX36;
    }
    unsigned total39=width39(pv,ticks+p.lead);
    if (total39<=p.lead) return 0;
    ticks=total39-p.lead;
    limit_ticks=total39;
    limit_ma=((pv+1000u)*total39+359u)/360u;
    if (limit_ma>limit_max_ma) limit_max_ma=limit_ma;
    TIM3_REG(0x38) = 16u;
    TIM3_REG(0x3c) = 16u + p.lead;
    TIM3_REG(0x2c) = 15u + ticks + p.lead;
    unsigned sent = 0;
    if (hw37) {
#ifdef BENCH58
        if (pair) {
            train41=2;
            if (total39==32 && !(ADC2_REG(0)&1u) && run37(0)) sent=2;
        } else
#endif
        {
        uint16_t begin41=(uint16_t)REG32(0x40000024u);
        sample_mv41=bat;
        while (sent<MAX36) {
            if (sent && !refresh36(sent)) break;
            if (sample_mv41>=CV_REF-100u || (ADC2_REG(0)&1u)) break;
            unsigned error41=CV_REF-sample_mv41;
            unsigned n=1u+error41/1000u;
            if (n>8) n=8;
#ifdef BENCH65
            unsigned train_cap=train_limit65(pv,sample_mv41,total39,
                !p.lead && !load.fold && load.state==DRIVE38 && thermal39==1000 &&
                current39==1000 && !trip42 && !pv48.block);
            if (n>train_cap) n=train_cap;
#else
            if ((!p.lead || sample_mv41<34000u) && n>4) n=4;
#endif
            unsigned elapsed41=(uint16_t)(REG32(0x40000024u)-begin41);
            if (elapsed41>=900u) break;
            unsigned slots=(900u-elapsed41)/17u;
            if (n>slots) n=slots;
            if (n>MAX36-sent) n=MAX36-sent;
            if (!n) break;
            /* Re-read voltage between trains. Reduce width immediately on
             * approach, never increase it beyond the slow loop request. */
            unsigned cap41=BASE37+p.lead+error41/400u;
            if (sample_mv41<34000u && cap41>40u) cap41=40u;
            unsigned out41=total39<cap41 ? total39 : cap41;
            TIM3_REG(0x2c)=15u+out41;
            limit_ticks=out41;
            ticks=out41-p.lead;
            train41=n;
            if (!run37(0)) break;
            sent+=n;
            if (load.fold) break;
        }
        }
        p.count=train41;
    } else
    {
    uint16_t last = 0;
    while (sent < p.count) {
        if (sent) {
            unsigned wait = 64;
            while ((TIM3_REG(0) & BIT(0)) && --wait) {}
            if (!wait || (TIM3_REG(0) & BIT(0)) || !(TIM3_REG(0x10) & 1u)) break;
            collect_timer_update();
            if ((ADC2_REG(0x4c) & 4095u) >= current_zero + FOLDBACK38) {
                load.fold=1;
                break;
            }
            while ((uint16_t)(REG32(0x40000024u) - last) < 17u && --wait) {}
            if (!wait) break;
            if (!(sent & 3u) && !refresh36(sent)) break;
        }
        if (ADC2_REG(0) & 1u) break;
        TIM3_REG(0) = BIT(3) | BIT(0);
        last = (uint16_t)REG32(0x40000024u);
        ++sent;
    }
    }
    issued35 += !!sent;
    if (hw37 ? !sent : sent<p.count) ++short36;
    report35 = (ticks+p.lead) | (ticks<<8) | (p.count<<16) | (sent<<24);
    return sent;
}

enum { REGULATION_PAUSE_MV = CV_TARGET_MV };
