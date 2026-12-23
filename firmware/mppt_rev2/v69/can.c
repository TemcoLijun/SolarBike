static inline void recover_can(struct runtime *r)
{
    /* Retry failed startup synchronization or a stuck TX mailbox between bursts. */
    int mailbox_stuck = !(CAN_REG(0x008) & BIT(26)) &&
                        milliseconds - can_mailbox_start >= 1500u;
    int bus_off = (CAN_REG(0x018) & BIT(2)) != 0u;
    if ((!r->can_ready || (mailbox_stuck && !bus_off)) &&
        milliseconds - r->last_can_reset >= 2000u) {
        echo_pending = 0;
        REG32(0x40021010u) |= BIT(25); /* RCC_APB1RSTR CAN1RST */
        REG32(0x40021010u) &= ~BIT(25);
        unsigned can_init_code = can_init();
        r->can_ready = can_init_code == 0u;
        r->last_can_reset = milliseconds;
        if (r->can_ready) can_send(0x123u, 4u, 0x44332211u, 0u);
    }
}

static inline unsigned report_phase(struct runtime *r, struct readings *m)
{
    /* 汇总运行阶段和诊断数据。设置待发位后，由下一窗口中的 can_poll() 逐帧发送。 */
    unsigned phase = 0u; /* Waiting for the startup delay. */
    if (r->regulation_fault) {
        phase = 4u;
    } else if (r->startup_complete || (int32_t)m->elapsed >= 0) {
        phase = r->regulation_pulsing ? 1u : 2u;
        if (protection_flags & BIT(1)) phase = 2u;
    }
    if (load.state==IDLE38 && !r->regulation_fault) phase=5;
    if (pv39 && !r->regulation_fault) phase=5;
    if (supervisor.pause && !r->regulation_fault) phase=5;
    return phase;
}

static inline void report_sensors(struct runtime *r, struct readings *m, unsigned phase)
{
    diag39[0]=pv39 | ((unsigned)(current39<1000 || load.fold)<<8) |
              ((unsigned)(uint16_t)hottest39<<16);
    diag39[1]=thermal39 | (current39<<16);
    diag38[0]=load.state | (load.fold<<8) | (load.quiet<<16);
    diag38[1]=current_zero | (m->current_sense_count<<16);
    bench_can_voltage[0] = m->pv_millivolts;
    bench_can_voltage[1] = m->bat_millivolts;
    bench_can_status[0] = (r->regulation_pulses & 0xffffu) |
                          (phase << 16) | (r->regulation_fault << 24);
    bench_can_status[1] = m->current_sense_count | ((milliseconds / 1000u & 0xffffu) << 16);
    /* Connector order J5, J6, J7 corresponds to TEMP1, TEMP3, TEMP2. */
    uint32_t near_ground = 0;
    uint32_t near_supply = 0;
    for (unsigned i = 0; i < 3; ++i) {
        if (m->sensors[i] <= 16u) near_ground |= BIT(i);
        if (m->sensors[i] >= 4079u) near_supply |= BIT(i);
    }
    bench_can_thermistors[0] = m->sensors[0] | ((uint32_t)m->sensors[1] << 16);
    bench_can_thermistors[1] = m->sensors[2] | (near_ground << 16) | (near_supply << 24);
    bench_can_pending = BIT(0) | BIT(1) | BIT(2);
    bench_can_pending |= BIT(20);
    bench_can_pending |= BIT(19);
    unsigned flags = protection_flags | (r->regulation_fault ? BIT(2) : 0u);
    unsigned detail = r->regulation_fault ? trip_temp_mask : m->temp_mask;
    uint16_t reported_raw = r->regulation_fault ? trip_current_raw : m->current_sense_count;
    bench_can_protection[0] = 1u | (flags << 8) | (r->regulation_fault << 16) | (detail << 24);
    bench_can_protection[1] = current_zero | ((uint32_t)reported_raw << 16);
    bench_can_temperature[0] = (uint16_t)ntc_deci_c(m->sensors[0]) |
                               ((uint32_t)(uint16_t)ntc_deci_c(m->sensors[1]) << 16);
    bench_can_temperature[1] = (uint16_t)ntc_deci_c(m->sensors[2]);
    bench_can_pending |= BIT(3) | BIT(4);
}

static inline void report_power(struct runtime *r, struct readings *m)
{
    if (RCC_APB1ENR & BIT(1)) collect_timer_update();
    diag42[0]=live42 | (loop42.mode<<8) | ((loop42.demand>>8)<<16) | ((timeout42&255u)<<24);
    diag42[1]=(output_current_ma(m->current_sense_count)&65535u) | ((2u*thermal39)<<16);
    bench_can_pending|=BIT(21);
    bench_can_pending|=BIT(22);
    observe_source(m->pv_millivolts,m->pv_milliamps,!r->startup_complete,
                   live42 && !r->regulation_fault && !trip42,m->bad48);
    service44();
    unsigned output_mv=calibrated_mv(m->repeated_mv);
    unsigned output_ma=diag42[1]&65535u;
    unsigned output_mw=(output_mv*output_ma+500u)/1000u;
    unsigned efficiency=pv48.power && output_mw<=pv48.power ?
        output_mw*1000u/pv48.power : 65535u;
    power52[0]=output_mw;
    power52[1]=efficiency | (pv48.target<<16);
    /* 14Ch 上报温控状态和最高温度，14Dh 上报热停、恢复次数及重叠命令和上限。 */
    policy_can[0]=supervisor.state | (supervisor.last_reason<<8) |
                  ((unsigned)(uint16_t)hottest39<<16);
    policy_can[1]=(output_mv&65535u) | ((2u*thermal39)<<16);
    policy_can[2]=(supervisor.stops&65535u) | (supervisor.starts<<16);
    policy_can[3]=(supervisor.stop_mv&65535u) | ((loop42.demand>>8)<<16)
                 | (pv48.ceiling<<24);
    policy_pending=3;
    /* V69 的 14Eh 汇总非零命令范围、平均值、更新数和启驱次数，取快照后清空统计。 */
    snapshot68(&window,report68);
    policy_pending|=16;
    policy_pending|=8;
    /* 147h 记录当前限幅原因。V69 的 06 表示退磁时序限制，停驱时该字段为零。 */
    status52[0]=METER_GOAL44 | (loop42.ref_ma<<16);
    status52[1]=(!live42 ? 0u : loop42.reason) | (PV_MODE<<8) |
        ((live42 ? (TAIL42+(loop42.demand>>8))*1000u/PERIOD42 : 0u)<<16);
    stats56[0]=start56.good|(start56.waiting<<8)|(start56.failures<<16)|(start56.peak<<24);
    stats56[1]=width_steps|(groups37<<16);
    start56.peak=0;
    bench_can_pending|=BIT(31);
    handoff55[0]=(entries55&65535u)|(exits55<<16);
    handoff55[1]=(first55&65535u)|(last_exit55<<16);
    bench_can_pending|=BIT(30);
    bench_can_pending|=BIT(27)|BIT(28)|BIT(29);
    /* 146h 上报校准输出、输入、运行秒数和瞬时命令。间歇驱动期间快照可能恰好为零。 */
    snap50[0]=(calibrated_mv(m->bat_millivolts)&65535u) | (m->pv_millivolts<<16);
    snap50[1]=((milliseconds/1000u)&65535u) | (r->reset_cause&0xff000000u)
              | ((live42 ? (loop42.demand>>8) : 0u)<<16);
    bench_can_pending|=BIT(26);
    bench_can_pending|=BIT(24)|BIT(25);
}

static inline void report_timing(struct runtime *r, struct readings *m, unsigned phase, uint16_t requests)
{
    service44();
    bench_can_pending|=BIT(23);
    /* 连续模式没有逐个脉冲请求，使用 0xFFFF 作标记。实际周期计数见 13Bh 的第 2～3 字节（从 0 起）。 */
    if (pwm_mode42) {
        /* Free-running cycles have no one-shot request count. */
        requests=0xffffu;
        boost_report=r->regulation_interval_us | ((uint32_t)completed_pulses<<16);
    }
    service44();
    timing_report[0] = completed_pulses | (r->samples << 16);
    pulse33[0] = requests | ((uint32_t)completed_pulses << 16);
    pulse33[1] = (phase << 16) | (r->regulation_fault << 24);
    if (pwm_mode42) pulse33[1]|=MASTER37(0x20)&65535u;
    else
    if (RCC_APB1ENR & BIT(1)) pulse33[1] |= TIM3_REG(0x20) & 0xffffu;
    bench_can_pending |= BIT(15);
    range_report = r->samples ? low_mv | (high_mv << 16) : 0u;
    held_samples = r->samples - issued35;
    slots35 = issued35 | (r->samples << 16);
    diag36[0] = checks36 | (short36 << 16);
    diag36[1] = reasons36 | (peak36 << 16);
    diag37[0] = fault37 | (PERIOD37<<8) | (extra37<<16) | (selftest37<<24);
    diag37[1] = groups37 | (fault_raw37<<16);
    groups37=0;
    bench_can_pending |= BIT(18);
    checks36 = short36 = reasons36 = peak36 = 0;
    bench_can_pending |= BIT(17);
    issued35 = 0;
    if (pwm_mode42 && !live42) report35=0;
    if (!requests) report35 = 0;
    bench_can_pending |= BIT(16);
    unsigned flags29 = 0u;
    if (r->regulation_fault || !r->samples || cv_overvoltage || cv_limited ||
        input39(m->pv_millivolts)) flags29 = 3u;
    else if (low_mv >= CV_RESUME_MV - 50u && high_mv <= CV_TARGET_MV + 50u)
        flags29 = 2u;
    else if (high_mv < CV_RESUME_MV && density == DUTY_ONE &&
             limit_ticks == TOP37+PREFIX37 &&
             !held_samples && ((report35 >> 16)&255u)==8u &&
             completed_pulses == requests)
        flags29 = 1u;
    feedback_report[0] = CV_REF | (((density * 1000u + 32768u) >> 16) << 16);
    feedback_report[1] = (m->repeated_mv & 65535u) | (flags29 << 16);
    bench_can_pending |= BIT(14);
    cv_select(!r->regulation_fault && (protection_flags & 1u) &&
              !input39(m->pv_millivolts));
    bench_can_pending |= BIT(12);
    cv_record(r->samples && (phase == 1u || phase == 2u), m->repeated_mv,
              low_mv, high_mv, held_samples);
    bench_can_pending |= BIT(11);
    cal_report[0] = calibrated_mv(m->bat_millivolts) |
                    (calibrated_mv(cv_report[1] & 65535u) << 16);
    cal_report[1] = calibrated_mv(cv_report[0] & 65535u) |
                    (calibrated_mv(cv_report[0] >> 16) << 16);
    bench_can_pending |= BIT(13);
    bench_can_pending |= BIT(10);
    low_mv = 65535u;
    high_mv = 0u;
    bench_can_pending |= BIT(9);
    timing_report[1] = r->samples ? ((r->adc_us + r->samples / 2u) / r->samples) |
                        (((r->control_us + r->samples / 2u) / r->samples) << 16) : 0u;
    service44();
    completed_pulses = 0;
    r->samples = r->adc_us = r->control_us = 0;
    bench_can_pending |= BIT(6);
    link_report[0] = LINK_VERSION | (phase << 8);
    link_report[1] = milliseconds;
    bench_can_pending |= BIT(7);
    limit_report[0] = limit_mv | (limit_ticks << 16);
    limit_report[1] = limit_ma | (limit_max_ma << 16);
    bench_can_pending |= BIT(8);
}

static inline void queue_telemetry(struct runtime *r, struct readings *m)
{
    unsigned phase = report_phase(r, m);
    report_sensors(r, m, phase);
    static unsigned previous_requests;
    uint16_t requests = (uint16_t)(r->regulation_pulses - previous_requests);
    previous_requests = r->regulation_pulses;
    boost_report = r->regulation_interval_us | ((uint32_t)requests << 16);
    bench_can_pending |= BIT(5);
    /* The slow ADC scan above outlasts the final one-shot in this window. */
    report_power(r, m);
    report_timing(r, m, phase, requests);
}
