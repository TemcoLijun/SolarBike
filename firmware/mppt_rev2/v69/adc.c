static inline void sample_inputs(struct runtime *r, struct readings *m)
{
    uint32_t pv_voltage_count = 0;

    uint32_t pv_current_count = 0;
    uint32_t bat_voltage_count = 0;
    uint16_t temp_raw[3] = {0};

    /* 轮询各路 ADC。慢循环内多次调用 service44()，用新采样复核退磁余量、电流和电压，
     * 及时更新连续 PWM，避免等待整轮采样结束。 */
    for (unsigned i = 0; i < sizeof inputs / sizeof inputs[0]; ++i) {
        enum mppt_adc_channel channel = inputs[i].channel;
        uint16_t raw = adc_read(channel);
        service44();
        if (channel >= MPPT_TEMP1 && channel <= MPPT_TEMP3) {
            temp_raw[channel - MPPT_TEMP1] = raw;
        }
        if (channel == MPPT_V_PV) {
            pv_voltage_count = raw;
        }
        if (channel == MPPT_V_BAT) {
            bat_voltage_count = raw;
        }
        if (channel == MPPT_I_CS) {
            m->current_sense_count = raw;
        }
        if (channel >= MPPT_I_PV4 && channel <= MPPT_I_PV1) {
            (void)raw;
            /* Discard first sample after changing channels. Spread the
             * next eight over switching cycles; service the PWM deadline. */
            unsigned total=0;
            for (unsigned k=0;k<8;k++) {
                unsigned sample=adc_read(channel);
                service44();
                if (sample>=4090u) m->bad48=1;
                total+=sample;
            }
            unsigned index=MPPT_I_PV1-channel;
            raw52[index]=(total+4u)/8u;
            pv_current_count+=pv_counts(index,raw52[index]);
        }
    }
    /* Nominal 3.3 V reference. PV divider is 25:1; each shunt chain is 1 V/A. */
    m->pv_millivolts = (pv_voltage_count * 82500u + 2047u) / 4095u;
    m->pv_milliamps = (pv_current_count * 3300u + 2047u) / 4095u;
    m->bat_millivolts = (bat_voltage_count * 82500u + 2047u) / 4095u;
    /* Independent telemetry only. Keep the fast protection path unchanged. */
    /* 输出电压再采八次求平均，供慢速监测使用。快速保护仍使用前面的即时采样。 */
    (void)adc_read(MPPT_V_BAT);
    unsigned sum = 0u;
    for (unsigned n = 0; n < 8u; ++n) {
        sum += adc_read(MPPT_V_BAT);
        service44();
    }
    m->repeated_mv = (sum * 82500u + 16380u) / 32760u;
    repeat_report = (m->bat_millivolts & 65535u) | (m->repeated_mv << 16);
    display_input(m);
    m->elapsed = milliseconds - r->regulation_start;
    /* 按板上接线重排三路温度，取最高有效值，单位为 0.1 ℃。无效通道记入 m->temp_mask。 */
    m->sensors[0] = temp_raw[0];
    m->sensors[1] = temp_raw[2];
    m->sensors[2] = temp_raw[1];

    hottest39=INT16_MIN;
    for (unsigned i = 0; i < 3; ++i) {
        int t=ntc_deci_c(m->sensors[i]);
        service44();
        if (t==INT16_MIN) m->temp_mask|=BIT(i);
        else if (t>hottest39) hottest39=t;
    }
}
