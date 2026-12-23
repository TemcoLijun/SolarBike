/* V69 直流台架。模块在同一编译单元中共享板级静态状态，保持原有中断入口。 */
#include "hardware.h"
#include "pwm.c"
#include "display.c"
#include "adc.c"
#include "protection.c"
#include "mppt.c"
#include "can.c"

static inline void initialize_board(struct runtime *r)
{
    /* 上电初始化。先关闭半桥，再配置采样、时基和通信，避免初始化期间误发脉冲。 */
    /* Reset clocks: HSI 8 MHz, APB2 8 MHz, ADC prescaled to 4 MHz. */
    RCC_APB2ENR |= BIT(2) | BIT(3) | BIT(4);
    (void)RCC_APB2ENR;
    disable_half_bridges();

    RCC_APB2ENR |= BIT(9);
    adc_init();

    RCC_APB2ENR |= BIT(0);
    (void)RCC_APB2ENR;
    AFIO_MAPR = 2u << 24; /* Disable JTAG to release PB4, retain SWD. */
    systick_start(1);
    SYST_CSR = BIT(2) | BIT(1) | BIT(0);
    /* CAN 初始化成功后发送心跳。失败时由后面的慢循环重试。 */
    unsigned can_init_code = can_init();
    r->can_ready = can_init_code == 0u;
    can_last_ack_ms = milliseconds;
    can_wait_ms = 3u; /* Bound both waits during recovery with IWDG running. */
    if (r->can_ready) can_send(0x123u, 4u, 0x44332211u, 0u);
    r->last_can_reset = milliseconds;
    /* 上电等待 3 秒。等待期间仍执行慢循环，采集电流零点和温度。 */
    r->regulation_start = milliseconds + START_DELAY_MS;
    /* 先保存复位来源再清除硬件标志。看门狗或软件复位会锁存故障。 */
    r->reset_cause = RCC_CSR;
    RCC_CSR |= BIT(24); /* Clear sticky reset flags for the next boot. */
    if (r->reset_cause & BIT(29)) protection_flags |= BIT(4);
    if (r->reset_cause & BIT(28)) protection_flags |= BIT(5);
    if (protection_flags & (BIT(4) | BIT(5))) {
        protection_latch(&r->regulation_fault, FAULT_RESET, 0xffffu, 0u);
    }
    /* 启动独立看门狗。主循环只有在毫秒计数推进时才喂狗。 */
    IWDG_KR = 0xccccu;
    IWDG_KR = 0x5555u;
    REG32(0x40003008u) = 255u; /* Reset prescaler /4, nominal 25.6 ms at 40 kHz. */
    while (REG32(0x4000300cu)) {}
    IWDG_KR = 0xaaaau;
}

static inline void initialize_timers(struct runtime *r)
{
    current_monitor_start();
    /* TIM2 free-runs at 1 MHz to schedule the bench pulses. */
    /* 初始调度间隔为 1 ms。TIM2 提供微秒计时，负责调度和连续驱动超时检查。 */
    r->regulation_interval_us = INITIAL_INTERVAL_US;
    if (!r->regulation_fault) boost_timer_init();
    if (fault37) r->regulation_fault=FAULT_RESET;

    RCC_APB1ENR |= BIT(0);
    (void)RCC_APB1ENR;
    REG32(0x40000028u) = 7u;      /* PSC */
    REG32(0x4000002cu) = 65535u;  /* ARR */
    REG32(0x40000014u) = BIT(0);  /* EGR: load prescaler */
    REG32(0x40000000u) = BIT(0);  /* CR1: start counter */
}

int main(void)
{
    struct runtime state = {.zero_min = 4095u};
    struct runtime *r = &state;
    /* 先关断半桥，再初始化 ADC、系统时基、CAN 和独立看门狗。 */
    initialize_board(r);
    uint32_t watchdog_tick = milliseconds;
    /* 启动电流监测和 TIM2 微秒计时，无故障时初始化升压定时器。 */
    initialize_timers(r);
    uint16_t last_regulation_tick = (uint16_t)REG32(0x40000024u);
    uint32_t last_sample = milliseconds;
    uint32_t last_can_poll = milliseconds;
    /* 主循环分两层。每个 500 ms 窗口内反复进行快速控制，窗口结束后执行一次慢速采样和上报。 */
    for (;;) {
        while ((uint32_t)(milliseconds - last_sample) < REPORT_MS) {
            uint32_t tick = milliseconds;
            if (tick != watchdog_tick) {
                watchdog_tick = tick;
                IWDG_KR = 0xaaaau;
            }
            /* 用 16 位差值处理 TIM2 回绕。这里判断控制更新是否到期，PWM 周期由硬件定时器产生。 */
            uint32_t regulation_now = milliseconds;
            uint16_t regulation_tick = (uint16_t)REG32(0x40000024u);
            int regulation_due =
                (uint16_t)(regulation_tick - last_regulation_tick) >= r->regulation_interval_us;
            /* Apply the startup delay once, even after the tick counter wraps. */
            if (!r->startup_complete && (int32_t)(regulation_now - r->regulation_start) >= 0)
                r->startup_complete = 1;
            if (!r->regulation_fault && regulation_due && r->startup_complete) {
                last_regulation_tick = regulation_tick;
                /* 快速采样并检查保护，按状态执行预充或连续 PWM。返回 0 时跳过本轮耗时统计和 CAN 轮询。 */
                if (!control_step(r, regulation_now, regulation_tick))
                    continue;
                r->control_us += (uint16_t)(REG32(0x40000024u) - regulation_tick);
            }
            /* 快速控制之间轮询 CAN，分次发送慢循环准备好的报文。 */
            if (r->can_ready && (bench_can_pending || last_can_poll != milliseconds)) {
                last_can_poll = milliseconds;
                can_poll();
            }
        }
        /* 进入慢循环。沿用固定的 500 ms 时间基准，避免把处理耗时累加到每个窗口。 */
        last_sample += REPORT_MS;
        /* 检查 CAN 初始化和发送邮箱状态，满足重试条件时重新初始化 CAN。 */
        recover_can(r);

        struct readings frame = {0};
        /* 采集输入电压、电流、输出电压和三路温度，更新输入显示缓存。 */
        sample_inputs(r, &frame);
        /* 按最高温度决定是否停驱或恢复。退出热暂停后重新验载。 */
        update_temperature(r, &frame);
        /* 读取输出电流采样，处理温度传感器故障。启动时用五次采样校准电流零点并设置过流阈值。 */
        check_current_zero(r, &frame);
        /* 汇总本窗口的测量值、故障和脉冲统计，标记待发报文，交给 can_poll() 分批发送。 */
        queue_telemetry(r, &frame);
        /* 将校准后的输出电压和换算后的输出电流写入显示缓存。 */
        display_output(&frame);
    }
}
