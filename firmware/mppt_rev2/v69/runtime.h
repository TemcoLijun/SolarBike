#pragma once
#include <stdint.h>

/* 仅主循环持有。中断共享的硬件状态仍由对应驱动管理。 */
struct runtime {
    int can_ready, startup_complete, regulation_pulsing;
    uint32_t last_can_reset, regulation_start, reset_cause;
    unsigned regulation_fault, regulation_pulses;
    uint16_t zero_min, zero_max, regulation_interval_us;
    unsigned zero_sum, zero_samples;
    uint32_t adc_us, control_us, samples;
};

/* 每个上报窗口重新采集，禁止用慢速快照替代快速保护采样。 */
struct readings {
    uint32_t pv_millivolts, pv_milliamps, bat_millivolts, repeated_mv;
    uint32_t current_sense_count, elapsed;
    uint16_t sensors[3];
    unsigned temp_mask, bad48;
};
