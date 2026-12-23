#include <stdint.h>
#include "../board.h"
static void service44(void);

#define REG32(address) (*(volatile uint32_t *)(address))
#define BIT(n) (1u << (n))
#define HSI_HZ 8000000u
#define MPPT_DISPLAY_BATTERY_CURRENT

#define RCC_APB2ENR REG32(0x40021018u)
#define RCC_APB1ENR REG32(0x4002101cu)
#define CAN_REG(offset) REG32(0x40006400u + (offset))
#define AFIO_MAPR   REG32(0x40010004u)
#define ADC_SR      REG32(0x40012400u)
#define ADC_CR2     REG32(0x40012408u)
#define ADC_SMPR1   REG32(0x4001240cu)
#define ADC_SMPR2   REG32(0x40012410u)
#define ADC_SQR3    REG32(0x40012434u)
#define ADC_DR      REG32(0x4001244cu)
#define USART_SR    REG32(0x40013800u)
#define USART_DR    REG32(0x40013804u)
#define USART_BRR   REG32(0x40013808u)
#define USART_CR1   REG32(0x4001380cu)
#define SYST_CSR    REG32(0xe000e010u)
#define SYST_RVR    REG32(0xe000e014u)
#define SYST_CVR    REG32(0xe000e018u)

static const struct {
    const char *name;
    enum mppt_adc_channel channel;
} inputs[] = {
    {"V_PV", MPPT_V_PV}, {"V_BAT", MPPT_V_BAT}, {"I_CS", MPPT_I_CS},
    {"TEMP1", MPPT_TEMP1}, {"TEMP2", MPPT_TEMP2}, {"TEMP3", MPPT_TEMP3},
    {"I_PV1", MPPT_I_PV1}, {"I_PV2", MPPT_I_PV2},
    {"I_PV3", MPPT_I_PV3}, {"I_PV4", MPPT_I_PV4},
};

static uintptr_t gpio_base(mppt_pin pin)
{
    return 0x40010800u + (unsigned)(pin.port - 'A') * 0x400u;
}

static void gpio_mode(mppt_pin pin, uint32_t mode)
{
    uintptr_t cr = gpio_base(pin) + (pin.bit >= 8 ? 4u : 0u);
    unsigned shift = (pin.bit % 8u) * 4u;
    REG32(cr) = (REG32(cr) & ~(15u << shift)) | (mode << shift);
}

/* Manufacturer diagram, {anode, cathode}, numbered as J9 contacts. */
#include "../drivers/display.inc"
static void disable_half_bridges(void)
{
    const mppt_pin pins[] = {mppt_pv_lin, mppt_pv_hin, mppt_bat_lin, mppt_bat_hin};
    for (unsigned i = 0; i < sizeof pins / sizeof pins[0]; ++i) {
        REG32(gpio_base(pins[i]) + 0x10u) = BIT(pins[i].bit + 16u); /* BSRR reset */
    }
    for (unsigned i = 0; i < sizeof pins / sizeof pins[0]; ++i) {
        gpio_mode(pins[i], 2u); /* 2 MHz push-pull output */
    }
}

#define RCC_CSR REG32(0x40021024u)
#define IWDG_KR REG32(0x40003000u)
#define ADC2_REG(offset) REG32(0x40012800u + (offset))
#include "config.h"
#include "protection.h"
#include "controller.h"
static struct guard45 u4guard;

enum {
    FAULT_TEMP = BIT(4),
    FAULT_OVERCURRENT = BIT(5),
    FAULT_CURRENT_SAMPLE = BIT(6),
    FAULT_RESET = BIT(7),
    /* Nominal PA2 gain 0.5 V/A, 3.3 V reference, thresholds above zero. */
    CURRENT_RELEASE_COUNTS = CC39-1,
    CURRENT_LIMIT_COUNTS = CC39,
    CURRENT_TRIP_COUNTS = CC39,
};

static uint16_t current_zero, trip_current_raw;
static unsigned protection_flags, trip_temp_mask;
static uint32_t bench_can_protection[2];
static uint32_t bench_can_temperature[2];

/* 10k pull-up, NTC R25=10k, B=3435 K. ADC at -40 to 125 C in 5 C steps. */
#include "../drivers/adc.inc"
static uint32_t can_last_ack_ms;
static int can_ack_seen;
static uint32_t link_report[2];
/* Single-point estimate. Control stays in raw feedback mV. */
#include "load.h"
#ifdef BENCH55
#ifdef BENCH56
#include "transition56.h"
static struct transition56 start56;
static unsigned stats56[2];
#ifdef CONTROL57
#include "supervisor57.h"
static struct supervisor57 supervisor;
static unsigned policy_pending, policy_can[4];
#ifdef BENCH58
#ifdef BENCH59
#include "trial59.h"
static struct trial59 trial;
static unsigned report59[2];
enum { LINK_VERSION = 59u };
#else
#ifdef BENCH60
#include "supervisor60.h"
#ifdef BENCH61
#ifdef BENCH62
#ifdef BENCH64
#ifdef BENCH65
#ifdef BENCH66
#ifdef BENCH67
#include "hold67.h"
#ifdef BENCH68
#include "window68.h"
enum { LINK_VERSION = 68u };
static struct window68 window;
static unsigned report68[2];
#else
enum { LINK_VERSION = 67u };
#endif
#else
enum { LINK_VERSION = 66u };
#endif
#else
enum { LINK_VERSION = 65u };
#endif
static unsigned exit65[2],entry_ms65;
#else
enum { LINK_VERSION = 64u };
#endif
#else
enum { LINK_VERSION = 62u };
#endif
#else
enum { LINK_VERSION = 61u };
#endif
#else
enum { LINK_VERSION = 60u };
#endif
#else
enum { LINK_VERSION = 58u };
#endif
#endif
#else
enum { LINK_VERSION = 57u };
#endif
#else
enum { LINK_VERSION = 56u };
#endif
#else
enum { LINK_VERSION = 55u };
#endif
static unsigned handoff55[2], entries55, exits55, first55, last_exit55;
#elif defined(SOFT54)
enum { LINK_VERSION = 54u };
#elif defined(BENCH53)
enum { LINK_VERSION = 53u };
#else
enum { LINK_VERSION = 52u };
#endif

static unsigned cv_overvoltage;
enum { DUTY_ONE = 65536u };
#include "startup.inc"
#include "../drivers/can.inc"
static unsigned snap50[2], status52[2], power52[2], raw52[4];
static unsigned bench_can_pending;
static uint32_t boost_report;
static uint32_t timing_report[2];
static uint32_t pulse33[2];
static uint16_t completed_pulses;
#include "packet35.h"
static unsigned report35, slots35, issued35;
static unsigned diag42[2];
static unsigned diag36[2], checks36, short36, reasons36, peak36;
static unsigned diag37[2];

static uint16_t boost_interval_us(uint32_t bat_mv)
{
    /* V26 settled at 4.48 V with 1.25 kohm at cold start. Raise the
     * request rate as BAT builds up, retaining long off-time near zero.
     * A falling BAT immediately selects the slower band again. */
    if (bat_mv < 2000u) return 1000u;
    if (bat_mv < 3000u) return 500u;
    if (bat_mv < 4000u) return 250u;
    if (bat_mv < 5000u) return 125u;
    return bat_mv < 16000u ? 100u : 75u;
}
static uint32_t bench_can_voltage[2];
static uint32_t bench_can_status[2];
static uint32_t bench_can_thermistors[2];

#include "../drivers/telemetry.inc"
/* Bench supervision only. These sampled limits do not drive the bridge. */

#define TIM3_REG(offset) REG32(0x40000400u + (offset))
#include "packet36.h"
#include "timer37.h"

#ifdef BENCH64
#include "bridge64.h"
#endif
#include "../drive42.h"
/* Cooperative feedback between slow ADC reads and during CAN recovery.
 * Only a complete, fresh PV/BAT/current set may renew the PWM deadline. */
static unsigned update_continuous(unsigned pv,unsigned bat,unsigned counts,unsigned refresh)
{
    if (fault37 || trip42 || !thermal39 || pv48.block) {
        if (live42) inhibit42();
        reset42();
        return 0;
    }
#ifdef SOFT54
#ifndef BENCH66
    ramp54(milliseconds);
#endif
#endif
#ifdef BENCH66
#ifdef BENCH67
    cv_overvoltage=hold67(cv_overvoltage,bat);
#else
    if (bat>=CV_TARGET_MV) cv_overvoltage=1;
#endif
    unsigned span=demand42(pv,bat,counts,
        load.state==DRIVE38 && !load.fold && !cv_overvoltage ? thermal39:0);
#else
    unsigned span=demand42(pv,bat,counts,thermal39);
#endif
    if ((!refresh || live42) && !trip42) {
#ifdef BENCH68
        unsigned starting=!live42;
#endif
        commit42(span);
#ifdef BENCH68
        if (live42 && span) record68(&window,span,starting);
#endif
    }
    return span;
}

static void service44(void)
{
    if (!live42 || trip42 || fault37) return;
    uint16_t left=(uint16_t)(T2_42(0x34)-T2_42(0x24));
    if (left>325u && left<=400u) return;
    unsigned pv=(adc_read(MPPT_V_PV)*82500u+2047u)/4095u;
    unsigned bat=(adc_read(MPPT_V_BAT)*82500u+2047u)/4095u;
    unsigned status=ADC2_REG(0);
    if (!live42 || trip42 || (status&3u)!=2u) return;
    unsigned raw=ADC2_REG(0x4c)&4095u;
    unsigned counts=raw>current_zero ? raw-current_zero : 0;
    if (pv48.block || input39(pv) || !use43(pv,bat,1) || bat>=RAW_TRIP ||
        counts>=CC39 || load.state!=DRIVE38 || load.fold) {
        inhibit42();
        if (bat>=RAW_TRIP) cv_overvoltage=1;
        if (counts>=CC39) seen39=load.fold=1;
        reset42();
        return;
    }
    update_continuous(pv,bat,counts,1);
}



#include "../drivers/startup_pwm.inc"


int main(void)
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
    int can_ready = can_init_code == 0u;
    can_last_ack_ms = milliseconds;
    can_wait_ms = 3u; /* Bound both waits during recovery with IWDG running. */
    if (can_ready) can_send(0x123u, 4u, 0x44332211u, 0u);
    uint32_t last_can_reset = milliseconds;
    int can_inhibit = 0;
    uint8_t resume_count = 0;
    const int regulation_enabled = 1;
    /* 上电等待 3 秒。等待期间仍执行慢循环，采集电流零点和温度。 */
    uint32_t regulation_start = milliseconds + 3000u;
    int startup_complete = 0;
    int regulation_pulsing = 0;
    unsigned regulation_fault = 0;
    unsigned regulation_pulses = 0;
    /* 先保存复位来源再清除硬件标志。看门狗或软件复位会锁存故障。 */
    uint32_t reset_cause = RCC_CSR;
    RCC_CSR |= BIT(24); /* Clear sticky reset flags for the next boot. */
    if (reset_cause & BIT(29)) protection_flags |= BIT(4);
    if (reset_cause & BIT(28)) protection_flags |= BIT(5);
    if (protection_flags & (BIT(4) | BIT(5))) {
        protection_latch(&regulation_fault, FAULT_RESET, 0xffffu, 0u);
    }
    /* 启动独立看门狗。主循环只有在毫秒计数推进时才喂狗。 */
    IWDG_KR = 0xccccu;
    IWDG_KR = 0x5555u;
    REG32(0x40003008u) = 255u; /* Reset prescaler /4, nominal 25.6 ms at 40 kHz. */
    while (REG32(0x4000300cu)) {}
    IWDG_KR = 0xaaaau;
    uint32_t watchdog_tick = milliseconds;
    current_monitor_start();
    uint16_t zero_min = 4095u, zero_max = 0u;
    unsigned zero_sum = 0, zero_samples = 0;
    /* TIM2 free-runs at 1 MHz to schedule the bench pulses. */
    /* 初始调度间隔为 1 ms。TIM2 提供微秒计时，负责调度和连续驱动超时检查。 */
    uint16_t regulation_interval_us = 1000u;
    if (!regulation_fault) boost_timer_init();
    if (fault37) regulation_fault=FAULT_RESET;

    RCC_APB1ENR |= BIT(0);
    (void)RCC_APB1ENR;
    REG32(0x40000028u) = 7u;      /* PSC */
    REG32(0x4000002cu) = 65535u;  /* ARR */
    REG32(0x40000014u) = BIT(0);  /* EGR: load prescaler */
    REG32(0x40000000u) = BIT(0);  /* CR1: start counter */
    uint16_t last_regulation_tick = (uint16_t)REG32(0x40000024u);
    /* The feedback controller pauses pulses without latching a power fault. */
    uint32_t last_sample = milliseconds;
    uint32_t adc_us = 0, control_us = 0, samples = 0;
    uint32_t last_can_poll = milliseconds;
    /* 主循环分两层。每个 500 ms 窗口内反复进行快速控制，窗口结束后执行一次慢速采样和上报。 */
    for (;;) {
        while ((uint32_t)(milliseconds - last_sample) < 500u) {
            uint32_t tick = milliseconds;
            if (tick != watchdog_tick) {
                watchdog_tick = tick;
                IWDG_KR = 0xaaaau;
            }
            /* 用 16 位差值处理 TIM2 回绕。这里判断控制更新是否到期，PWM 周期由硬件定时器产生。 */
            uint32_t regulation_now = milliseconds;
            uint16_t regulation_tick = (uint16_t)REG32(0x40000024u);
            int regulation_due =
                (uint16_t)(regulation_tick - last_regulation_tick) >= regulation_interval_us;
            /* Apply the startup delay once, even after the tick counter wraps. */
            if (!startup_complete && (int32_t)(regulation_now - regulation_start) >= 0)
                startup_complete = 1;
            int regulation_window = startup_complete;
            /* 启动等待已结束、无锁存故障且调度到期，才进入本轮功率控制。 */
            if (regulation_enabled && !regulation_fault && regulation_due && regulation_window) {
                last_regulation_tick = regulation_tick;
                /* 快速采样。pv_mv 为输入电压，bat_mv 为输出电压，单位均为 mV，尚未做表计校准。 */
                /* Keep the ADC sequence and acquisition times. Overlap the
                 * PV conversion arithmetic with the BAT acquisition. */
                uint32_t pv_raw = adc_read(MPPT_V_PV);
                ADC_SQR3 = MPPT_V_BAT;
                ADC_CR2 |= BIT(22);
                uint32_t pv_mv = (pv_raw * 82500u + 2047u) / 4095u;
                __asm volatile ("" : : "r"(pv_mv) : "memory");
                while (!(ADC_SR & BIT(1))) {}
                uint32_t bat_mv = ((uint16_t)ADC_DR * 82500u + 2047u) / 4095u;
                adc_us += (uint16_t)(REG32(0x40000024u) - regulation_tick);
                ++samples;
                unsigned mv16 = bat_mv > 65535u ? 65535u : bat_mv;
                if (mv16 < low_mv) low_mv = mv16;
                if (mv16 > high_mv) high_mv = mv16;
                pv39=input39(pv_mv);
                unsigned faults=0;
                /* 检查 ADC2 电流采样和模拟看门狗。counts 是扣除零点后的 ADC 计数。 */
                uint32_t adc_status = ADC2_REG(0x00);
                uint16_t raw = (uint16_t)ADC2_REG(0x4c);
                if (adc_status & BIT(0)) {
                    protection_flags |= BIT(3); /* Sticky ADC analog watchdog event. */
                    ADC2_REG(0x00)=~BIT(0);
                }
                if (!(adc_status & BIT(1)) || !(protection_flags & BIT(0))) {
                    faults |= FAULT_CURRENT_SAMPLE;
                }
                uint32_t counts = raw > current_zero ? raw - current_zero : 0u;
                regulate39(regulation_now,counts,adc_status&1u);
                if (counts>=CC39 || (adc_status&1u)) protection_flags |= BIT(1);
                else protection_flags &= ~BIT(1);
                /* 温控禁止或输入侧阻断时退出连续模式，清除本轮输出建立和跌落判据。 */
                if (!thermal39 || pv48.block) {
                    if (pwm_mode42) leave42();
                    regulation_pulsing=report35=0;
                    u4guard.established=u4guard.low_active=u4guard.falling=0;
                    if (!faults && !trip42) goto sampled42;
                }
                /* 功率级保护见 guard45.h 的 watch45()。在有效驱动阶段，原始输出曾达到 42 V 后，
                 * 连续三次低于 30 V 会锁存 04，首个低压样本就会在下方暂停驱动。 */
                if (watch45(&u4guard,regulation_now,pv_mv,bat_mv,raw,
                        pwm_mode42 ? loop42.demand>>8 : (report35>>8)&255u,
                        trip42,load.state==PROBE38 || load.state==DRIVE38))
                    faults|=BIT(3);
                /* Block the first suspect sample, not just the third.
                 * Do not let the startup driver re-energize a collapsed rail. */
                /* 等待低压复核时跳过连续驱动和启动脉冲，防止预充路径重新送能。 */
                if (!faults && u4guard.falling) {
                    if (pwm_mode42) inhibit42();
                    regulation_pulsing=0;
                    report35=0;
                    goto sampled42;
                }
                /* 故障确认后先停驱，再锁存故障。下一轮快速控制会被 regulation_fault 拦截。 */
                if (faults && pwm_mode42) inhibit42();
                if (faults) {
                    protection_latch(&regulation_fault, faults, raw, 0u);
                } else {
                    /* 先检查输入、温控、电流和负载条件。允许启动试探不代表可以接管连续 PWM。 */
                    int permit38=!pv39 && !pv48.block &&
                        thermal39 && (use43(pv_mv,bat_mv,pwm_mode42) || counts<limit47(thermal39)) &&
                        allow38(&load,regulation_now,bat_mv,counts);
                    /* V68 的 use43() 按输入和输出电压检查退磁余量，计算见 direct66.c 的 available54()。 */
                    unsigned use42=use43(pv_mv,bat_mv,pwm_mode42);
#ifdef SOFT54
                    if (load.state!=DRIVE38) use42=0;
#endif
#ifdef BENCH56
                    /* 尚未接管时由 qualify56() 复核。连续三轮启动脉冲数量和时序余量均合格才允许切换。 */
                    if (!pwm_mode42)
                        use42=qualify56(&start56,regulation_now,pv_mv,bat_mv,
                            permit38 && load.state==DRIVE38 && !trip42 && !fault37 &&
                            !(protection_flags&BIT(1)) && !cv_overvoltage);
#endif
                    if (!use42 && !pwm_mode42) reset42();
                    /* 连续驱动路径。pwm_mode42 表示定时器已接管，live42 表示当前正在输出脉冲。 */
                    if (use42 || pwm_mode42) {
                        collect_timer_update();
                        regulation_interval_us=75;
                        unsigned trip=trip42;
                        /* 保护触发、负载许可失效或退磁余量不足时先停驱，再决定是否交还定时器。 */
                        if (trip || !permit38 || (protection_flags&BIT(1)) || !use42 ||
                            bat_mv>=STOP42 || fault37) {
                            if (pwm_mode42) inhibit42();
#ifdef BENCH65
#ifdef BENCH67
                            /* Already inhibited. Do not re-enter the startup
                             * driver while the verified output is high. */
                            /* V67 起，满足 retain67() 条件的高压暂停只保留定时器归属，输出仍关闭。 */
                            unsigned retain=retain67(pwm_mode42,pv_mv,bat_mv,
                                load.state==DRIVE38 && permit38 && !load.fold &&
                                !(protection_flags&BIT(1)) && !fault37,trip);
                            if (!use42 && pwm_mode42 && !retain) {
#else
                            if (!use42 && pwm_mode42) {
#endif
                                unsigned age=regulation_now-entry_ms65;
                                exit65[0]=(pv_mv&65535u)|(bat_mv<<16);
                                exit65[1]=(age>65535u ? 65535u:age) |
                                    ((loop42.demand>>8)<<16) |
                                    ((load.state!=DRIVE38 ? 2u:1u)<<24);
                            }
#endif
                            if (trip&1u || bat_mv>=RAW_TRIP) cv_overvoltage=1;
                            if (trip&2u) seen39=load.fold=1;
                            reset42();
                            /* Never clear a deadline/bootstrap failure that
                             * arrived after the foreground status snapshot. */
                            __asm volatile ("cpsid i" ::: "memory");
                            trip42&=~(trip&3u);
                            __asm volatile ("cpsie i" ::: "memory");
#ifdef BENCH55
#ifdef BENCH67
                            if (!use42 && pwm_mode42 && !retain) {
#else
                            if (!use42 && pwm_mode42) {
#endif
#ifdef BENCH56
                                fallback56(&start56,regulation_now);
#endif
                                ++exits55;
                                last_exit55=bat_mv;
                            }
#endif
#ifdef BENCH67
                            /* 不能保留连续模式时退出接管。后续必须重新通过启动资格检查。 */
                            if (!use42 && !retain) leave42();
                        } else if (!cv_overvoltage || bat_mv<=RELEASE67) {
#else
                            if (!use42) leave42();
                        } else if (!cv_overvoltage || bat_mv<=CV_RESUME_MV) {
#endif
                            cv_overvoltage=0;
#ifndef BENCH66
                            if (!pwm_mode42 && !loop42.mode) handoff43(report35,bat_mv);
#endif
#ifdef BENCH55
                            unsigned entering=!pwm_mode42;
#endif
                            /* V68 在 update_continuous() 中检查高压回差，再由 demand42() 限制重叠拍数。
                             * commit42() 将结果写入 TIM1，零拍停驱。这里的 75 µs 是控制更新间隔。 */
                            unsigned span=update_continuous(pv_mv,bat_mv,counts,0);
                            if (live42) {
#ifdef BENCH55
                                if (entering) {
                                    if (!entries55) first55=bat_mv;
#ifdef BENCH65
                                    entry_ms65=regulation_now;
#endif
                                    ++entries55;
                                }
#endif
                                limit_ticks=HIN42;
#ifdef BENCH64
                                report35=(HIN42-1u) | ((span+TAIL42)<<8) | (loop42.mode<<16) | BIT(31);
#else
                                report35=HIN42 | ((span+TAIL42)<<8) | (loop42.mode<<16) | BIT(31);
#endif
                                ++issued35;
                            }
                        }
                        regulation_pulsing=live42;
#ifndef BENCH56
                        density=loop42.demand*256u/MAX_OVER42;
#endif
                        if (!live42) report35=0;
                        /* 连续路径已处理完毕，直接汇总耗时，避免同一轮再走启动路径。 */
                        goto sampled42;
                    }
                    /* 启动和验载路径。根据输入、负载状态及输出电压决定是否请求 TIM3 脉冲。 */
                    if (pv39 || load.state==IDLE38 || load.state==SETTLE38)
                        regulation_pulsing=feedback_drive(bat_mv,regulation_now,1);
                    else regulation_pulsing=permit38 && !(protection_flags & BIT(1)) &&
                        feedback_drive(bat_mv,regulation_now,0);
                    regulation_interval_us = boost_interval_us(bat_mv);
                    if (regulation_pulsing
                        && !(protection_flags & BIT(1))
                    ) {
                        /* Catch a conversion that finished during the decisions above. */
                        /* 发脉冲前再次检查电流看门狗，防止沿用本轮早些时候的许可。 */
                        if (ADC2_REG(0x00) & BIT(0)) {
                            protection_flags |= BIT(3);
                            seen39=load.fold=1;
                            ADC2_REG(0x00)=~BIT(0);
                            continue;
                        }
                        /* 记录实际发出的脉冲数，下一轮接管判断使用这个值。 */
                        unsigned sent=bench_transfer_checked(pv_mv, bat_mv);
#ifdef BENCH56
                        start56.last_train=sent;
#endif
                        regulation_pulses += sent;
                        if (fault37) protection_latch(&regulation_fault,
                            fault37==2 ? FAULT_OVERCURRENT : FAULT_RESET,
                            fault37==2 ? fault_raw37 : raw,0);
                    }
                }
sampled42:
                control_us += (uint16_t)(REG32(0x40000024u) - regulation_tick);
            }
            /* 快速控制之间轮询 CAN，分次发送慢循环准备好的报文。 */
            if (can_ready && (bench_can_pending || last_can_poll != milliseconds)) {
                last_can_poll = milliseconds;
                can_poll();
            }
        }
        /* 进入慢循环。沿用固定的 500 ms 时间基准，避免把处理耗时累加到每个窗口。 */
        last_sample += 500u;
        /* Retry failed startup synchronization or a stuck TX mailbox between bursts. */
        int mailbox_stuck = !(CAN_REG(0x008) & BIT(26)) &&
                            milliseconds - can_mailbox_start >= 1500u;
        int bus_off = (CAN_REG(0x018) & BIT(2)) != 0u;
        if ((!can_ready || (mailbox_stuck && !bus_off)) &&
            milliseconds - last_can_reset >= 2000u) {
            echo_pending = 0;
            REG32(0x40021010u) |= BIT(25); /* RCC_APB1RSTR CAN1RST */
            REG32(0x40021010u) &= ~BIT(25);
            can_init_code = can_init();
            can_ready = can_init_code == 0u;
            last_can_reset = milliseconds;
            if (can_ready) can_send(0x123u, 4u, 0x44332211u, 0u);
        }
        uint32_t pv_voltage_count = 0;
        unsigned bad48=0;
        uint32_t pv_current_count = 0;
        uint32_t bat_voltage_count = 0;
        uint16_t temp_raw[3] = {0};
        uint32_t current_sense_count = 0;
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
                current_sense_count = raw;
            }
            if (channel >= MPPT_I_PV4 && channel <= MPPT_I_PV1) {
                (void)raw;
                /* Discard first sample after changing channels. Spread the
                 * next eight over switching cycles; service the PWM deadline. */
                unsigned total=0;
                for (unsigned k=0;k<8;k++) {
                    unsigned sample=adc_read(channel);
                    service44();
                    if (sample>=4090u) bad48=1;
                    total+=sample;
                }
                unsigned index=MPPT_I_PV1-channel;
                raw52[index]=(total+4u)/8u;
                pv_current_count+=pv_counts(index,raw52[index]);
            }
        }
        /* Nominal 3.3 V reference. PV divider is 25:1; each shunt chain is 1 V/A. */
        uint32_t pv_millivolts = (pv_voltage_count * 82500u + 2047u) / 4095u;
        uint32_t pv_milliamps = (pv_current_count * 3300u + 2047u) / 4095u;
        uint32_t bat_millivolts = (bat_voltage_count * 82500u + 2047u) / 4095u;
        /* Independent telemetry only. Keep the fast protection path unchanged. */
        /* 输出电压再采八次求平均，供慢速监测使用。快速保护仍使用前面的即时采样。 */
        (void)adc_read(MPPT_V_BAT);
        unsigned sum = 0u;
        for (unsigned n = 0; n < 8u; ++n) {
            sum += adc_read(MPPT_V_BAT);
            service44();
        }
        unsigned repeated_mv = (sum * 82500u + 16380u) / 32760u;
        repeat_report = (bat_millivolts & 65535u) | (repeated_mv << 16);
        display_frames[0] = display_number(pv_millivolts, BIT(24));
        display_frames[1] = display_number(pv_milliamps, BIT(23));
        uint32_t elapsed = milliseconds - regulation_start;
        /* 按板上接线重排三路温度，取最高有效值，单位为 0.1 ℃。无效通道记入 temp_mask。 */
        const uint16_t sensors[] = {temp_raw[0], temp_raw[2], temp_raw[1]};
        unsigned temp_mask = 0u;
        hottest39=INT16_MIN;
        int cv_cool = 1;
        for (unsigned i = 0; i < 3; ++i) {
            int t=ntc_deci_c(sensors[i]);
            service44();
            if (t==INT16_MIN) temp_mask|=BIT(i);
            else if (t>hottest39) hottest39=t;
        }
#ifdef CONTROL57
        /* V68 达到 75 ℃ 停驱。降至 60 ℃ 及以下且输入、零点、输出放电等恢复条件
         * 连续满足 5 秒后才解除热暂停。已锁存故障不走热恢复路径。 */
        unsigned was_paused=supervisor.pause;
        unsigned vin_ok=!input39(pv_millivolts) && !pv48.block;
        unsigned fault_now=temp_mask || regulation_fault || fault37 || u4guard.code || (trip42&12u);
#ifdef BENCH60
        thermal39=supervise60(&supervisor,milliseconds,hottest39,calibrated_mv(repeated_mv),
#else
        thermal39=supervise57(&supervisor,milliseconds,hottest39,calibrated_mv(repeated_mv),
#endif
            startup_complete && load.state==DRIVE38 && vin_ok,
            vin_ok && startup_complete && !trip42 && (protection_flags&1u) &&
            repeated_mv<4000u && bat_millivolts<4000u,fault_now);
        /* 进入或退出热暂停时清除控制和交接状态，恢复后从重新验载开始。 */
        if ((was_paused!=0)!=(supervisor.pause!=0) && !fault_now) {
            /* Invalidate ALL pre-pause ownership, including stale DRIVE38.
             * Requalify a discharged resistor load before PWM is rearmed. */
            if (pwm_mode42) leave42();
            reset42();
            start56=(struct transition56){0};
            load=(struct load38){.state=PROBE38,.since=milliseconds,.last=milliseconds};
            feedback_drive(0,milliseconds,1);
            regulation_pulsing=report35=0;
            regulation_interval_us=1000;
            pv48.valid=0;
        }
#else
        thermal39=temperature39(hottest39);
#endif
        uint32_t current_status = ADC2_REG(0x00);
        current_sense_count = ADC2_REG(0x4c);
        if (!thermal39 && pwm_mode42) leave42();
        /* 温度传感器异常单独锁存，不能按普通过温等待降温恢复。 */
        if (temp_mask) {
            if (pwm_mode42) inhibit42();
            protection_latch(&regulation_fault, FAULT_TEMP, current_sense_count, temp_mask);
        }
        /* 启动阶段用五次慢循环采样校准电流零点。零点和波动范围合格后配置过流阈值。 */
        if (!regulation_fault && zero_samples < 5u) {
            uint16_t raw = (uint16_t)current_sense_count;
            if (!(current_status & BIT(1))) {
                protection_latch(&regulation_fault, FAULT_CURRENT_SAMPLE, raw, 0u);
            } else {
                if (raw < zero_min) zero_min = raw;
                if (raw > zero_max) zero_max = raw;
                zero_sum += raw;
                ++zero_samples;
            }
            if (zero_samples == 5u) {
                current_zero = (zero_sum + 2u) / 5u;
                if (zero_max > 64u || (unsigned)(zero_max - zero_min) > 12u) {
                    protection_latch(&regulation_fault, FAULT_CURRENT_SAMPLE, raw, 0u);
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
        /* 汇总运行阶段和诊断数据。设置待发位后，由下一窗口中的 can_poll() 逐帧发送。 */
        unsigned phase = 0u; /* Waiting for the startup delay. */
        if (!regulation_enabled) {
            phase = 5u; /* Telemetry only, bridge disabled. */
        } else if (regulation_fault) {
            phase = 4u;
        } else if (can_inhibit) {
            phase = 5u;
        } else if (
                   startup_complete ||
                   (int32_t)elapsed >= 0) {
            phase = regulation_pulsing ? 1u : 2u;
            if (protection_flags & BIT(1)) phase = 2u;
        }
        if (load.state==IDLE38 && !regulation_fault) phase=5;
        if (pv39 && !regulation_fault) phase=5;
#ifdef CONTROL57
        if (supervisor.pause && !regulation_fault) phase=5;
#endif
        diag39[0]=pv39 | ((unsigned)(current39<1000 || load.fold)<<8) |
                  ((unsigned)(uint16_t)hottest39<<16);
        diag39[1]=thermal39 | (current39<<16);
        diag38[0]=load.state | (load.fold<<8) | (load.quiet<<16);
        diag38[1]=current_zero | (current_sense_count<<16);
        bench_can_voltage[0] = pv_millivolts;
        bench_can_voltage[1] = bat_millivolts;
        bench_can_status[0] = (regulation_pulses & 0xffffu) |
                              (phase << 16) | (regulation_fault << 24);
        bench_can_status[1] = current_sense_count | ((milliseconds / 1000u & 0xffffu) << 16);
        /* Connector order J5, J6, J7 corresponds to TEMP1, TEMP3, TEMP2. */
        uint32_t near_ground = 0;
        uint32_t near_supply = 0;
        for (unsigned i = 0; i < 3; ++i) {
            if (sensors[i] <= 16u) near_ground |= BIT(i);
            if (sensors[i] >= 4079u) near_supply |= BIT(i);
        }
        bench_can_thermistors[0] = sensors[0] | ((uint32_t)sensors[1] << 16);
        bench_can_thermistors[1] = sensors[2] | (near_ground << 16) | (near_supply << 24);
        bench_can_pending = BIT(0) | BIT(1) | BIT(2);
        bench_can_pending |= BIT(20);
        bench_can_pending |= BIT(19);
        unsigned flags = protection_flags | (regulation_fault ? BIT(2) : 0u);
        unsigned detail = regulation_fault ? trip_temp_mask : temp_mask;
        uint16_t reported_raw = regulation_fault ? trip_current_raw : current_sense_count;
        bench_can_protection[0] = 1u | (flags << 8) | (regulation_fault << 16) | (detail << 24);
        bench_can_protection[1] = current_zero | ((uint32_t)reported_raw << 16);
        bench_can_temperature[0] = (uint16_t)ntc_deci_c(sensors[0]) |
                                   ((uint32_t)(uint16_t)ntc_deci_c(sensors[1]) << 16);
        bench_can_temperature[1] = (uint16_t)ntc_deci_c(sensors[2]);
        bench_can_pending |= BIT(3) | BIT(4);
        static unsigned previous_requests;
        uint16_t requests = (uint16_t)(regulation_pulses - previous_requests);
        previous_requests = regulation_pulses;
        boost_report = regulation_interval_us | ((uint32_t)requests << 16);
        bench_can_pending |= BIT(5);
        /* The slow ADC scan above outlasts the final one-shot in this window. */
        if (RCC_APB1ENR & BIT(1)) collect_timer_update();
        diag42[0]=live42 | (loop42.mode<<8) | ((loop42.demand>>8)<<16) | ((timeout42&255u)<<24);
        diag42[1]=output_current_ma(current_sense_count) | (MA39<<16);
        diag42[1]=(diag42[1]&65535u) | ((2u*thermal39)<<16);
        bench_can_pending|=BIT(21);
        bench_can_pending|=BIT(22);
        observe_source(pv_millivolts,pv_milliamps,!startup_complete,
                       live42 && !regulation_fault && !trip42,bad48);
        service44();
        unsigned output_mv=calibrated_mv(repeated_mv);
        unsigned output_ma=diag42[1]&65535u;
        unsigned output_mw=(output_mv*output_ma+500u)/1000u;
        unsigned efficiency=pv48.power && output_mw<=pv48.power ?
            output_mw*1000u/pv48.power : 65535u;
        power52[0]=output_mw;
        power52[1]=efficiency | (pv48.target<<16);
#ifdef CONTROL57
        /* 14Ch 上报温控状态和最高温度，14Dh 上报热停、恢复次数及重叠命令和上限。 */
        policy_can[0]=supervisor.state | (supervisor.last_reason<<8) |
                      ((unsigned)(uint16_t)hottest39<<16);
        policy_can[1]=(output_mv&65535u) | ((2u*thermal39)<<16);
        policy_can[2]=(supervisor.stops&65535u) | (supervisor.starts<<16);
        policy_can[3]=(supervisor.stop_mv&65535u) | ((loop42.demand>>8)<<16)
                     | (pv48.ceiling<<24);
        policy_pending=3;
#ifdef BENCH68
        /* V68 的 14Eh 汇总非零命令范围、平均值、更新数和启驱次数，取快照后清空统计。 */
        snapshot68(&window,report68);
        policy_pending|=16;
#endif
#ifdef BENCH65
        policy_pending|=8;
#endif
#ifdef BENCH59
        cap59=step59(&trial,output_mv,loop42.demand>>8,
            live42 && !trip42 && !fault_now && vin_ok && thermal39==1000 &&
            pv_millivolts>=22000 && pv_millivolts<=24500 &&
            output_ma<200 && load.state==DRIVE38 && !load.fold);
        report59[0]=trial.phase|(cap59<<8)|(trial.a<<16);
        report59[1]=trial.b|(trial.c<<16);
        policy_pending|=4;
#endif
#endif
        /* 147h 记录当前限幅原因。V68 的 06 表示退磁时序限制，停驱时该字段为零。 */
        status52[0]=METER_GOAL44 | (loop42.ref_ma<<16);
        status52[1]=(!live42 ? 0u : loop42.reason) | (PV_MODE<<8) |
            ((live42 ? (TAIL42+(loop42.demand>>8))*1000u/PERIOD42 : 0u)<<16);
#ifdef BENCH55
#ifdef BENCH56
        stats56[0]=start56.good|(start56.waiting<<8)|(start56.failures<<16)|(start56.peak<<24);
        stats56[1]=width_steps|(groups37<<16);
        start56.peak=0;
        bench_can_pending|=BIT(31);
#endif
        handoff55[0]=(entries55&65535u)|(exits55<<16);
        handoff55[1]=(first55&65535u)|(last_exit55<<16);
        bench_can_pending|=BIT(30);
#endif
        bench_can_pending|=BIT(27)|BIT(28)|BIT(29);
        /* 146h 上报校准输出、输入、运行秒数和瞬时命令。间歇驱动期间快照可能恰好为零。 */
        snap50[0]=(calibrated_mv(bat_millivolts)&65535u) | (pv_millivolts<<16);
        snap50[1]=((milliseconds/1000u)&65535u) | (reset_cause&0xff000000u)
                  | ((live42 ? (loop42.demand>>8) : 0u)<<16);
        bench_can_pending|=BIT(26);
        bench_can_pending|=BIT(24)|BIT(25);
        service44();
        bench_can_pending|=BIT(23);
        /* 连续模式没有逐个脉冲请求，使用 0xFFFF 作标记。实际周期计数见 13Bh 的第 2～3 字节（从 0 起）。 */
        if (pwm_mode42) {
            /* Free-running cycles have no one-shot request count. */
            requests=0xffffu;
            boost_report=regulation_interval_us | ((uint32_t)completed_pulses<<16);
        }
        service44();
        timing_report[0] = completed_pulses | (samples << 16);
        pulse33[0] = requests | ((uint32_t)completed_pulses << 16);
        pulse33[1] = (phase << 16) | (regulation_fault << 24);
#ifdef BENCH64
        if (pwm_mode42) pulse33[1]|=MASTER37(0x20)&65535u;
        else
#endif
        if (RCC_APB1ENR & BIT(1)) pulse33[1] |= TIM3_REG(0x20) & 0xffffu;
        bench_can_pending |= BIT(15);
        range_report = samples ? low_mv | (high_mv << 16) : 0u;
        held_samples = samples - issued35;
        slots35 = issued35 | (samples << 16);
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
        if (regulation_fault || !samples || cv_overvoltage || cv_limited || !cv_cool ||
            input39(pv_millivolts)) flags29 = 3u;
        else if (low_mv >= CV_RESUME_MV - 50u && high_mv <= CV_TARGET_MV + 50u)
            flags29 = 2u;
        else if (high_mv < CV_RESUME_MV && density == DUTY_ONE &&
                 limit_ticks == TOP37+PREFIX37 &&
                 !held_samples && ((report35 >> 16)&255u)==8u &&
                 completed_pulses == requests)
            flags29 = 1u;
        feedback_report[0] = CV_REF | (((density * 1000u + 32768u) >> 16) << 16);
        feedback_report[1] = (repeated_mv & 65535u) | (flags29 << 16);
        bench_can_pending |= BIT(14);
        cv_select(!regulation_fault && cv_cool && (protection_flags & 1u) &&
                  !input39(pv_millivolts));
        bench_can_pending |= BIT(12);
        cv_record(samples && (phase == 1u || phase == 2u), repeated_mv,
                  low_mv, high_mv, held_samples);
        bench_can_pending |= BIT(11);
        cal_report[0] = calibrated_mv(bat_millivolts) |
                        (calibrated_mv(cv_report[1] & 65535u) << 16);
        cal_report[1] = calibrated_mv(cv_report[0] & 65535u) |
                        (calibrated_mv(cv_report[0] >> 16) << 16);
        bench_can_pending |= BIT(13);
        bench_can_pending |= BIT(10);
        low_mv = 65535u;
        high_mv = 0u;
        bench_can_pending |= BIT(9);
        timing_report[1] = samples ? ((adc_us + samples / 2u) / samples) |
                            (((control_us + samples / 2u) / samples) << 16) : 0u;
        service44();
        completed_pulses = 0;
        samples = adc_us = control_us = 0;
        bench_can_pending |= BIT(6);
        link_report[0] = LINK_VERSION | (phase << 8) | ((uint32_t)can_inhibit << 16) |
                         ((uint32_t)resume_count << 24);
        link_report[1] = milliseconds;
        bench_can_pending |= BIT(7);
        limit_report[0] = limit_mv | (limit_ticks << 16);
        limit_report[1] = limit_ma | (limit_max_ma << 16);
        bench_can_pending |= BIT(8);
        /* 更新显示缓存中的输出电压和电流，随后开始下一个快速控制窗口。 */
        /* R46 is 50 mOhm and U11 has nominal gain 10, giving 0.5 V/A. */
        uint32_t output_milliamps = output_current_ma(current_sense_count);
        display_frames[2] = display_number(calibrated_mv(bat_millivolts), BIT(24));
        display_frames[3] = display_number(output_milliamps, BIT(23));
    }
}
