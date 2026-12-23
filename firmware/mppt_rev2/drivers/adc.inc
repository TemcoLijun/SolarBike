static int16_t ntc_deci_c(uint16_t raw)
{
    static const uint16_t adc[] = {
        3936, 3882, 3813, 3729, 3627, 3507, 3368, 3210, 3037, 2850,
        2654, 2451, 2248, 2048, 1854, 1669, 1496, 1337, 1191, 1059,
        940, 834, 740, 657, 584, 519, 462, 412, 368, 329, 295, 265, 238, 215
    };
    if (raw > adc[0]) return INT16_MIN;
    for (int i = 1; i < (int)(sizeof adc / sizeof adc[0]); ++i) {
        if (raw >= adc[i]) {
            int span = adc[i-1] - adc[i];
            int delta = adc[i-1] - raw;
            return -400 + (i-1) * 50 + (delta * 50 + span / 2) / span;
        }
    }
    return INT16_MIN;
}

void mppt_safe_outputs(void)
{
    RCC_APB2ENR |= BIT(2) | BIT(3);
    (void)RCC_APB2ENR;
    disable_half_bridges();
}

static void current_monitor_start(void)
{
    RCC_APB2ENR |= BIT(10); /* ADC2, independent of ADC1 voltage/NTC reads */
    (void)RCC_APB2ENR;
    ADC2_REG(0x10) = 4u << (3u * MPPT_I_CS);
    ADC2_REG(0x34) = MPPT_I_CS;
    ADC2_REG(0x08) = BIT(0);
    uint32_t start = milliseconds;
    while ((uint32_t)(milliseconds - start) < 2u) {}
    ADC2_REG(0x08) |= BIT(3);
    while (ADC2_REG(0x08) & BIT(3)) {}
    ADC2_REG(0x08) |= BIT(2);
    while (ADC2_REG(0x08) & BIT(2)) {}
    ADC2_REG(0x08) |= BIT(1) | (7u << 17) | BIT(20);
    ADC2_REG(0x08) |= BIT(22);
}

static void protection_latch(unsigned *fault, unsigned reason, uint16_t raw,
                             unsigned temp_mask)
{
    if (*fault == 0u) {
        trip_current_raw = raw;
        trip_temp_mask = temp_mask;
        *fault = reason;
        disable_half_bridges();
    }
}

static uint32_t output_current_ma(uint32_t raw)
{
    uint32_t counts = raw > current_zero ? raw - current_zero : 0u;
    return (counts * 6600u + 2047u) / 4095u;
}

static void systick_start(uint32_t milliseconds)
{
    SYST_CSR = 0;
    SYST_RVR = (HSI_HZ / 1000u) * milliseconds - 1u;
    SYST_CVR = 0;
    SYST_CSR = BIT(2) | BIT(0); /* Core clock, polling only */
}

static void wait_tick(void)
{
    while (!(SYST_CSR & BIT(16))) {}
}

static void adc_init(void)
{
    for (unsigned i = 0; i < sizeof inputs / sizeof inputs[0]; ++i) {
        unsigned channel = inputs[i].channel;
        if (channel < 10u) {
            gpio_mode((mppt_pin){'A', channel}, 0u);
            ADC_SMPR2 |= 7u << (3u * channel);
        } else {
            gpio_mode((mppt_pin){'C', channel - 10u}, 0u);
            ADC_SMPR1 |= 7u << (3u * (channel - 10u));
        }
    }
    /* PA0/PA1 use low-impedance voltage dividers. Keep other channels at 239.5 cycles. */
    ADC_SMPR2 = (ADC_SMPR2 & ~0x3fu) | 2u | (2u << 3); /* 13.5 cycles, PA0/PA1 only */
    ADC_CR2 = BIT(0);
    systick_start(1);
    wait_tick();
    ADC_CR2 |= BIT(3); /* RSTCAL */
    while (ADC_CR2 & BIT(3)) {}
    ADC_CR2 |= BIT(2); /* CAL */
    while (ADC_CR2 & BIT(2)) {}
    ADC_CR2 |= (7u << 17) | BIT(20); /* Regular software trigger */
}

static uint16_t adc_read(enum mppt_adc_channel channel)
{
    ADC_SQR3 = channel;
    ADC_CR2 |= BIT(22); /* SWSTART */
    while (!(ADC_SR & BIT(1))) {}
    return (uint16_t)ADC_DR;
}


