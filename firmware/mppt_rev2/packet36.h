#ifndef PACKET36_H
#define PACKET36_H
/* V36 resistor bench only. Revalidate every four hardware one-shots.
 * The filtered output shunt cannot detect instantaneous inductor peaks. */
#ifdef MPPT_BENCH41
static unsigned sample_mv41;
enum { MAX36=64 }; /* Fallback if TIM2 stalls, independent of the time slice. */
#else
enum { MAX36=24 };
#endif

static inline unsigned packet_count36(unsigned bat)
{
    if (bat < 38000u || bat >= 52800u) return 1;
    return bat >= 52500u ? 4 : bat >= 52000u ? 8 :
           bat >= 51000u ? 16 : MAX36;
}

/* Use a bounded conversion instead of adc_read's open-ended wait with
 * LIN asserted. On timeout release LIN before draining the ADC. */
static inline unsigned sample36(unsigned ch)
{
    ADC_SQR3 = ch;
    ADC_CR2 |= BIT(22);
    for (unsigned n=0; n<32; ++n)
        if (ADC_SR & BIT(1)) return (uint16_t)ADC_DR;
    return 4096;
}

static inline int refresh36(unsigned sent)
{
    ++checks36;
    if (TIM3_REG(0) & BIT(0)) { reasons36 |= 1; return 0; }
    REG32(0x40010810u) = BIT(6);
    uint16_t start = REG32(0x40000024u);
    unsigned pv = sample36(MPPT_V_PV);
    unsigned bat = pv == 4096 ? 4096 : sample36(MPPT_V_BAT);
    unsigned wait=64;
    uint16_t elapsed;
    do {
        elapsed=(uint16_t)(REG32(0x40000024u)-start);
    } while (elapsed<21 && --wait);
    REG32(0x40010810u) = BIT(22);
    if (bat == 4096) {
        reasons36 |= 2;
        /* Late conversion must not be attributed to the next channel.
         * The independent watchdog resets on a stuck ADC with gates low. */
        while (!(ADC_SR & BIT(1))) {}
        (void)ADC_DR;
        return 0;
    }
    if (elapsed<21 || elapsed>75) { reasons36 |= 4; return 0; }
    unsigned mv=(bat*82500u+2047u)/4095u;
#ifdef MPPT_BENCH41
    sample_mv41=mv;
#endif
    if (mv>peak36) peak36=mv>65535u ? 65535u : mv;
    unsigned vin=(pv*82500u+2047u)/4095u;
    unsigned reject=0;
#ifdef MPPT_BENCH39
    pv39=input39(vin);
    if (pv39 ||
#ifndef MPPT_BENCH40
        (vin+1000u)*limit_ticks>990000u ||
#endif
        (TIM3_REG(0x3c)>16u && mv<vin+4000u)) reject |= 8;
#else
    if (vin<23000 || vin>23750) reject |= 8;
#endif
#ifdef MPPT_BENCH38
    if (mv<GROUP_MIN38 || mv>=CV_REF-100u) reject |= 16;
#elif defined(MPPT_BENCH37)
    if (mv<38000 || mv>=CV_REF-100u) reject |= 16;
#else
    if (mv<38000 || mv>=52800) reject |= 16;
#endif
    if (mv>=RAW_TRIP) cv_overvoltage=1;
    unsigned status=ADC2_REG(0);
#ifdef MPPT_BENCH38
    if ((status&3u)!=2u || (ADC2_REG(0x4c)&4095u)>=current_zero+FOLDBACK38)
#else
    if ((status&3u)!=2u || (ADC2_REG(0x4c)&4095u)>=current_zero+62u)
#endif
        reject |= 32;
#ifdef MPPT_BENCH37
    if (sent>=MAX36) reject |= 64;
#else
    if (sent>=packet_count36(mv)) reject |= 64;
#endif
    reasons36 |= reject;
    return reject==0;
}
#endif
