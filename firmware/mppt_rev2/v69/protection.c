static inline int allow_drive(struct runtime *r, uint32_t regulation_now,
                               unsigned pv_mv, unsigned bat_mv, uint16_t raw,
                               unsigned adc_status, unsigned *current)
{
    unsigned faults=0;
    /* 检查 ADC2 电流采样和模拟看门狗。counts 是扣除零点后的 ADC 计数。 */
    if (adc_status & BIT(0)) {
        protection_flags |= BIT(3); /* Sticky ADC analog watchdog event. */
        ADC2_REG(0x00)=~BIT(0);
    }
    if (!(adc_status & BIT(1)) || !(protection_flags & BIT(0))) {
        faults |= FAULT_CURRENT_SAMPLE;
    }
    *current = raw > current_zero ? raw - current_zero : 0u;
    regulate39(regulation_now,*current,adc_status&1u);
    if (*current>=CC39 || (adc_status&1u)) protection_flags |= BIT(1);
    else protection_flags &= ~BIT(1);
    /* 温控禁止或输入侧阻断时退出连续模式，清除本轮输出建立和跌落判据。 */
    if (!thermal39 || pv48.block) {
        if (pwm_mode42) leave42();
        r->regulation_pulsing=report35=0;
        u4guard.established=u4guard.low_active=u4guard.falling=0;
        if (!faults && !trip42) return 0;
    }
    /* 功率级保护见 guard45.h 的 watch45()。在有效驱动阶段，原始输出曾达到 42 V 后，
     * 连续三次低于 30 V 会锁存 04，首个低压样本就会在下方暂停驱动。 */
    if (watch45(&u4guard,regulation_now,pv_mv,bat_mv,raw,
            pwm_mode42 ? loop42.demand>>8 : (report35>>8)&255u,
            trip42,load.state==PROBE38 || load.state==DRIVE38))
        faults|=BIT(3);
    /* 等待低压复核时跳过连续驱动和启动脉冲，防止预充路径重新送能。 */
    if (!faults && u4guard.falling) {
        if (pwm_mode42) inhibit42();
        r->regulation_pulsing=0;
        report35=0;
        return 0;
    }
    /* 故障确认后先停驱，再锁存故障。下一轮快速控制会被 r->regulation_fault 拦截。 */
    if (faults && pwm_mode42) inhibit42();
    if (faults) {
        protection_latch(&r->regulation_fault, faults, raw, 0u);
        return 0;
    }
    return 1;
}

static inline void update_temperature(struct runtime *r, struct readings *m)
{
    /* V69 达到 75 ℃ 停驱。降至 60 ℃ 及以下且输入、零点、输出放电等恢复条件
     * 连续满足 5 秒后才解除热暂停。已锁存故障不走热恢复路径。 */
    unsigned was_paused=supervisor.pause;
    unsigned vin_ok=!input39(m->pv_millivolts) && !pv48.block;
    unsigned fault_now=m->temp_mask || r->regulation_fault || fault37 || u4guard.code || (trip42&12u);
    thermal39=supervise60(&supervisor,milliseconds,hottest39,calibrated_mv(m->repeated_mv),
        r->startup_complete && load.state==DRIVE38 && vin_ok,
        vin_ok && r->startup_complete && !trip42 && (protection_flags&1u) &&
        m->repeated_mv<4000u && m->bat_millivolts<4000u,fault_now);
    /* 进入或退出热暂停时清除控制和交接状态，恢复后从重新验载开始。 */
    if ((was_paused!=0)!=(supervisor.pause!=0) && !fault_now) {
        if (pwm_mode42) leave42();
        reset42();
        start56=(struct transition56){0};
        load=(struct load38){.state=PROBE38,.since=milliseconds,.last=milliseconds};
        feedback_drive(0,milliseconds,1);
        r->regulation_pulsing=report35=0;
        r->regulation_interval_us=INITIAL_INTERVAL_US;
        pv48.valid=0;
    }
}

static inline void check_current_zero(struct runtime *r, struct readings *m)
{
    uint32_t current_status = ADC2_REG(0x00);
    m->current_sense_count = ADC2_REG(0x4c);
    if (!thermal39 && pwm_mode42) leave42();
    /* 温度传感器异常单独锁存，不能按普通过温等待降温恢复。 */
    if (m->temp_mask) {
        if (pwm_mode42) inhibit42();
        protection_latch(&r->regulation_fault, FAULT_TEMP, m->current_sense_count, m->temp_mask);
    }
    /* 启动阶段用五次慢循环采样校准电流零点。零点和波动范围合格后配置过流阈值。 */
    if (!r->regulation_fault && r->zero_samples < ZERO_SAMPLES) {
        uint16_t raw = (uint16_t)m->current_sense_count;
        if (!(current_status & BIT(1))) {
            protection_latch(&r->regulation_fault, FAULT_CURRENT_SAMPLE, raw, 0u);
        } else {
            if (raw < r->zero_min) r->zero_min = raw;
            if (raw > r->zero_max) r->zero_max = raw;
            r->zero_sum += raw;
            ++r->zero_samples;
        }
        if (r->zero_samples == ZERO_SAMPLES) {
            current_zero = (r->zero_sum + ZERO_SAMPLES/2u) / ZERO_SAMPLES;
            if (r->zero_max > 64u || (unsigned)(r->zero_max - r->zero_min) > 12u) {
                protection_latch(&r->regulation_fault, FAULT_CURRENT_SAMPLE, raw, 0u);
            } else {
                ADC2_REG(0x28) = 0; /* LTR */
                ADC2_REG(0x24) = current_zero + CURRENT_TRIP_COUNTS - 1u; /* HTR */
                ADC2_REG(0x00) = 0; /* Clear AWD before enabling it. */
                ADC2_REG(0x04) = BIT(23) | BIT(9) | MPPT_I_CS;
                protection_flags |= BIT(0);
            }
        }
    }
    service44();
}
