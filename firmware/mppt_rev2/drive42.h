#ifndef DRIVE42_H
#define DRIVE42_H
#define T2_42(x) REG32(0x40000000u+(x))
#define A1_42(x) REG32(0x40012400u+(x))
static volatile unsigned live42, trip42, timeout42;
static unsigned pwm_mode42;
static void inhibit42(void)
{
#ifdef BENCH64
    inhibit64();
#endif
    /* Force both channels inactive even if the counter is mid-pulse. */
    TIM3_REG(0x18)=4u<<12;
    TIM3_REG(0x1c)=4u<<4;
    TIM3_REG(0)=0;
    T2_42(0x0c)=0;
    ADC2_REG(4)&=~BIT(6);
    A1_42(4)=0;
    live42=0;
}
void timer_deadline42(void)
{
    if ((T2_42(0x10)&2u) && live42) {
        inhibit42();
        ++timeout42;
        trip42|=4u;
    }
    T2_42(0x10)=~2u;
}
void adc_trip42(void)
{
    unsigned cause=(A1_42(0)&1u)|((ADC2_REG(0)&1u)<<1);
    if (live42 && cause) {
        inhibit42();
        trip42|=cause;
    }
    /* Preserve ADC2 AWD for the foreground limiter. */
    A1_42(0)=~1u;
}
static void arm_deadline42(void)
{
    T2_42(0x34)=(uint16_t)(T2_42(0x24)+400u);
    T2_42(0x10)=~2u;
    T2_42(0x0c)=2;
}
static void leave42(void)
{
    if (!pwm_mode42) return;
    inhibit42();
#ifdef BENCH64
    restore64();
#endif
    TIM3_REG(0x20)=0;
    TIM3_REG(0x18)=7u<<12;
    TIM3_REG(0x1c)=7u<<4;
    TIM3_REG(0x38)=16;
    TIM3_REG(0x3c)=16;
    TIM3_REG(0x2c)=31;
    TIM3_REG(0)=BIT(3);
    TIM3_REG(0x14)=1;
    previous37=COUNT37(0x24);
    TIM3_REG(0x20)=BIT(4)|BIT(8);
    pwm_mode42=0;
    reset42();
}
static void commit42(unsigned overlap)
{
    if (!overlap || overlap>MAX_OVER42) {
        if (live42) inhibit42();
        return;
    }
    if (live42) {
#ifdef BENCH64
#ifdef BENCH66
        if (MASTER37(0x38)!=lin_ref64(overlap))
#endif
            MASTER37(0x38)=lin_ref64(overlap);
#else
        /* Only CCR3 varies. Its preload transfers at counter wrap. */
        TIM3_REG(0x3c)=HIN42-overlap;
#endif
        if (live42) arm_deadline42();
        return;
    }
    if (trip42 || (TIM3_REG(0)&1u) || (ADC2_REG(0)&1u)) return;
    MASTER37(0)=0;
    TIM3_REG(8)=0;
    TIM3_REG(0x20)=0;
    TIM3_REG(0)=0;
    /* Initial bootstrap refresh with both timer outputs inactive. */
    REG32(0x40010810u)=BIT(6);
    unsigned start=T2_42(0x24), budget=64;
    while ((uint16_t)(T2_42(0x24)-start)<21u && --budget) {}
    REG32(0x40010810u)=BIT(22);
    pwm_mode42=1;
    if (!budget || (uint16_t)(T2_42(0x24)-start)>75u) {
        trip42|=8u;
        return;
    }
#ifdef BENCH64
    prepare64(overlap);
#else
    TIM3_REG(0x18)=(6u<<12)|BIT(11);
    TIM3_REG(0x1c)=(7u<<4)|BIT(3);
    TIM3_REG(0x2c)=PERIOD42-1;
    TIM3_REG(0x38)=0;
    TIM3_REG(0x3c)=PERIOD42;
    TIM3_REG(0x14)=1;
    previous37=COUNT37(0x24);
    TIM3_REG(0x38)=HIN42;
    TIM3_REG(0x3c)=HIN42-overlap;
    TIM3_REG(0x20)=BIT(4)|BIT(8);
#endif
    A1_42(0x24)=(RAW_TRIP*4095u)/82500u;
    A1_42(0x28)=0;
    A1_42(0)=~1u;
    REG32(0xe000e100u)=BIT(18)|BIT(28);
    __asm volatile ("cpsid i" ::: "memory");
    live42=1;
    arm_deadline42();
    A1_42(4)=BIT(23)|BIT(9)|BIT(6)|MPPT_V_BAT;
    ADC2_REG(4)|=BIT(6);
#ifdef BENCH64
    MASTER37(0x44)=IDLE64|BIT(15);
    MASTER37(0)=BIT(7)|1u;
#else
    TIM3_REG(0)=BIT(7)|1u;
#endif
    __asm volatile ("cpsie i" ::: "memory");
}
#endif
