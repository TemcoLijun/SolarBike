static inline void run_continuous(struct runtime *r, uint32_t regulation_now,
                                  unsigned pv_mv, unsigned bat_mv, unsigned counts,
                                  int permit38, unsigned use42)
{
    collect_timer_update();
    r->regulation_interval_us=CONTROL_US;
    unsigned trip=trip42;
    /* 保护触发、负载许可失效或退磁余量不足时先停驱，再决定是否交还定时器。 */
    if (trip || !permit38 || (protection_flags&BIT(1)) || !use42 ||
        bat_mv>=STOP42 || fault37) {
        if (pwm_mode42) inhibit42();
        /* V67 起，满足 retain67() 条件的高压暂停只保留定时器归属，输出仍关闭。 */
        unsigned retain=retain67(pwm_mode42,pv_mv,bat_mv,
            load.state==DRIVE38 && permit38 && !load.fold &&
            !(protection_flags&BIT(1)) && !fault37,trip);
        if (!use42 && pwm_mode42 && !retain) {
            unsigned age=regulation_now-entry_ms65;
            exit65[0]=(pv_mv&65535u)|(bat_mv<<16);
            exit65[1]=(age>65535u ? 65535u:age) |
                ((loop42.demand>>8)<<16) |
                ((load.state!=DRIVE38 ? 2u:1u)<<24);
        }
        if (trip&1u || bat_mv>=RAW_TRIP) cv_overvoltage=1;
        if (trip&2u) seen39=load.fold=1;
        reset42();
        /* Never clear a deadline/bootstrap failure that
         * arrived after the foreground status snapshot. */
        __asm volatile ("cpsid i" ::: "memory");
        trip42&=~(trip&3u);
        __asm volatile ("cpsie i" ::: "memory");
        if (!use42 && pwm_mode42 && !retain) {
            fallback56(&start56,regulation_now);
            ++exits55;
            last_exit55=bat_mv;
        }
        /* 不能保留连续模式时退出接管。后续必须重新通过启动资格检查。 */
        if (!use42 && !retain) leave42();
    } else if (!cv_overvoltage || bat_mv<=RELEASE67) {
        cv_overvoltage=0;
        unsigned entering=!pwm_mode42;
        /* V69 在 update_continuous() 中检查高压回差，再由 demand42() 限制重叠拍数。
         * commit42() 将结果写入 TIM1，零拍停驱。这里的 75 µs 是控制更新间隔。 */
        unsigned span=update_continuous(pv_mv,bat_mv,counts,0);
        if (live42) {
            if (entering) {
                if (!entries55) first55=bat_mv;
                entry_ms65=regulation_now;
                ++entries55;
            }
            limit_ticks=HIN42;
            report35=(HIN42-1u) | ((span+TAIL42)<<8) | (loop42.mode<<16) | BIT(31);
            ++issued35;
        }
    }
    r->regulation_pulsing=live42;
    if (!live42) report35=0;
}

static inline int run_precharge(struct runtime *r, uint32_t regulation_now,
                               unsigned pv_mv, unsigned bat_mv, uint16_t raw, int permit38)
{
    /* 启动和验载路径。根据输入、负载状态及输出电压决定是否请求 TIM3 脉冲。 */
    if (pv39 || load.state==IDLE38 || load.state==SETTLE38)
        r->regulation_pulsing=feedback_drive(bat_mv,regulation_now,1);
    else r->regulation_pulsing=permit38 && !(protection_flags & BIT(1)) &&
        feedback_drive(bat_mv,regulation_now,0);
    r->regulation_interval_us = boost_interval_us(bat_mv);
    if (r->regulation_pulsing && !(protection_flags & BIT(1))) {
        /* 发脉冲前再次检查电流看门狗，防止沿用本轮早些时候的许可。 */
        if (ADC2_REG(0x00) & BIT(0)) {
            protection_flags |= BIT(3);
            seen39=load.fold=1;
            ADC2_REG(0x00)=~BIT(0);
            return 0;
        }
        /* 记录实际发出的脉冲数，下一轮接管判断使用这个值。 */
        unsigned sent=bench_transfer_checked(pv_mv, bat_mv);
        start56.last_train=sent;
        r->regulation_pulses += sent;
        if (fault37) protection_latch(&r->regulation_fault,
            fault37==2 ? FAULT_OVERCURRENT : FAULT_RESET,
            fault37==2 ? fault_raw37 : raw,0);
    }
    return 1;
}

/* 返回 0 只表示启动前检测到电流看门狗事件，本轮跳过耗时统计和 CAN 轮询。 */
static inline int control_step(struct runtime *r, uint32_t regulation_now, uint16_t regulation_tick)
{
    /* 快速采样。pv_mv 为输入电压，bat_mv 为输出电压，单位均为 mV，尚未做表计校准。 */
    uint32_t pv_raw = adc_read(MPPT_V_PV);
    ADC_SQR3 = MPPT_V_BAT;
    ADC_CR2 |= BIT(22);
    uint32_t pv_mv = (pv_raw * 82500u + 2047u) / 4095u;
    __asm volatile ("" : : "r"(pv_mv) : "memory");
    while (!(ADC_SR & BIT(1))) {}
    uint32_t bat_mv = ((uint16_t)ADC_DR * 82500u + 2047u) / 4095u;
    r->adc_us += (uint16_t)(REG32(0x40000024u) - regulation_tick);
    ++r->samples;
    unsigned mv16 = bat_mv > 65535u ? 65535u : bat_mv;
    if (mv16 < low_mv) low_mv = mv16;
    if (mv16 > high_mv) high_mv = mv16;
    pv39=input39(pv_mv);
    uint32_t adc_status = ADC2_REG(0x00);
    uint16_t raw = (uint16_t)ADC2_REG(0x4c);
    unsigned counts;
    if (!allow_drive(r, regulation_now, pv_mv, bat_mv, raw, adc_status, &counts))
        return 1;

    /* 先检查输入、温控、电流和负载条件。允许启动试探不代表可以接管连续 PWM。 */
    int permit38=!pv39 && !pv48.block &&
        thermal39 && (use43(pv_mv,bat_mv,pwm_mode42) || counts<limit47(thermal39)) &&
        allow38(&load,regulation_now,bat_mv,counts);
    /* V69 的 use43() 按输入和输出电压检查退磁余量，计算见 direct66.c 的 available54()。 */
    unsigned use42=use43(pv_mv,bat_mv,pwm_mode42);
    if (load.state!=DRIVE38) use42=0;
    /* 尚未接管时由 qualify56() 复核。连续三轮启动脉冲数量和时序余量均合格才允许切换。 */
    if (!pwm_mode42)
        use42=qualify56(&start56,regulation_now,pv_mv,bat_mv,
            permit38 && load.state==DRIVE38 && !trip42 && !fault37 &&
            !(protection_flags&BIT(1)) && !cv_overvoltage);
    if (!use42 && !pwm_mode42) reset42();
    /* 连续驱动路径。pwm_mode42 表示定时器已接管，live42 表示当前正在输出脉冲。 */
    if (use42 || pwm_mode42) {
        run_continuous(r, regulation_now, pv_mv, bat_mv, counts, permit38, use42);
        return 1;
    }
    return run_precharge(r, regulation_now, pv_mv, bat_mv, raw, permit38);
}
