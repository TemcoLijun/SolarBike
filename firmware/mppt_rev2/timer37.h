#ifndef TIMER37_H
#define TIMER37_H
#define MASTER37(o) REG32(0x40012c00u+(o))
#define COUNT37(o) REG32(0x40000800u+(o))
static unsigned fault37, previous37;
static unsigned groups37, selftest37, fault_raw37;

static void stop37(unsigned reason)
{
    MASTER37(0)=0;
    TIM3_REG(8)=0;
    TIM3_REG(0x20)=0;
    TIM3_REG(0)=0;
    disable_half_bridges();
    fault37=reason;
}

/* TIM1 OC1REF -> TIM3 ITR0. TIM3 PWM2 one-shot ends with both pins
 * low. TIM4 counts TIM3 update events (ITR2), even during IRQ latency. */
#ifdef MPPT_BENCH41
static unsigned train41=1;
#endif
static int run37(unsigned test)
{
    unsigned before=COUNT37(0x24);
#ifdef MPPT_BENCH41
    unsigned n=test ? 4u : train41;
    if (!n || n>8) { stop37(3); return 0; }
    MASTER37(0x30)=n-1;
#else
    const unsigned n=4;
#endif
    MASTER37(0x14)=1;
    MASTER37(0x10)=0;
    MASTER37(0)=BIT(3)|1u;
    unsigned budget=128*n;
    while (MASTER37(0)&1u) {
        if (!--budget) { stop37(1); return 0; }
        if (!test) {
            unsigned status=ADC2_REG(0);
            if (status&3u) {
                unsigned raw=ADC2_REG(0x4c)&4095u;
#ifdef MPPT_BENCH39
                if ((status&1u) || raw>=current_zero+CC39) {
                    /* Stop scheduling triggers. Let the active one-shot
                     * finish low before the next voltage/current check. */
                    MASTER37(0)=0;
                    MASTER37(0x24)=0;
                    load.fold=seen39=1;
                    ADC2_REG(0)=~1u;
                    return 0;
                }
#else
#ifdef MPPT_BENCH38
                if (raw>=current_zero+FOLDBACK38) load.fold=1;
                if ((status&1u) || raw>=current_zero+CURRENT_LIMIT_COUNTS) {
#else
                if ((status&1u) || raw>=current_zero+62u) {
#endif
                    fault_raw37=raw;
                    stop37(2);
                    return 0;
                }
#endif
            }
        }
    }
    if ((TIM3_REG(0)&1u) || (uint16_t)(COUNT37(0x24)-before)!=n) {
        stop37(3);
        return 0;
    }
    if (!test) ++groups37;
    return 1;
}
static int init37(void)
{
    RCC_APB2ENR |= BIT(11);
    RCC_APB1ENR |= BIT(2);
    (void)RCC_APB1ENR;
    MASTER37(0)=BIT(3);
    MASTER37(0x2c)=PERIOD37-1;
    MASTER37(0x30)=3;
    MASTER37(0x34)=12;
    MASTER37(0x18)=7u<<4;
    MASTER37(4)=4u<<4;
    TIM3_REG(4)=2u<<4;
    TIM3_REG(8)=6;
    COUNT37(0x2c)=65535;
    COUNT37(8)=(2u<<4)|7;
    COUNT37(0)=1;
    /* Exercise the entire chain before CCER or the GPIO mux is enabled. */
    if (!run37(1)) return 0;
    selftest37=1;
    previous37=COUNT37(0x24);
    TIM3_REG(0x10)=0;
    return 1;
}
#endif
