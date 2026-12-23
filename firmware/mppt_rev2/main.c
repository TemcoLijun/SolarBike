#include <stdint.h>
#include "board.h"
#ifdef MPPT_BENCH44
static void service44(void);
#else
#define service44() ((void)0)
#endif
#ifdef MPPT_SHADOW30
#include "shadow30.h"
#if !defined(MPPT_BENCH_CAN_TELEMETRY_ONLY) || !defined(MPPT_BENCH_PROTECTION)
#error V30 requires telemetry-only mode and reset protection
#endif
static struct shadow30 model30;
static uint32_t model_report[4];
#endif

#define REG32(address) (*(volatile uint32_t *)(address))
#define BIT(n) (1u << (n))
#define HSI_HZ 8000000u
#if defined(MPPT_BENCH_BATTERY_OUTPUT) || defined(MPPT_BENCH_CAN_TELEMETRY_ONLY)
#define MPPT_DISPLAY_BATTERY_CURRENT
#endif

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
static const uint8_t display_pairs[][2] = {
    {6,1}, {2,5}, {2,3}, {2,1}, {1,3}, {1,5}, {5,1}, {1,2},
    {3,6}, {3,5}, {3,2}, {3,1}, {2,4}, {2,6}, {3,4}, {4,3},
    {5,3}, {6,3}, {5,2}, {5,4}, {4,2}, {4,5}, {6,2},
    {6,4}, {6,5},
};

/* Bit order: digit 1 A–G/DP, digit 2 A–G/DP, digit 3 A–G, A, V. */
static volatile uint32_t display_frames[4];
static volatile uint32_t milliseconds;
#ifdef MPPT_CAN6
static volatile uint32_t echo_display;
static volatile uint32_t echo_started;
static int echo_pending;
#endif

static uint32_t display_number(uint32_t milliunits, uint32_t unit_segment)
{
    static const uint8_t digits[] = {
        0x3f, 0x06, 0x5b, 0x4f, 0x66, 0x6d, 0x7d, 0x07, 0x7f, 0x6f,
    };
    uint32_t value = (milliunits + 5u) / 10u;
    uint32_t point = BIT(7);
    if (value >= 1000u) {
        value = (milliunits + 50u) / 100u;
        point = BIT(15);
    }
    return unit_segment | point | digits[value / 100u] |
           ((uint32_t)digits[(value / 10u) % 10u] << 8) |
           ((uint32_t)digits[value % 10u] << 16);
}

void systick_handler(void)
{
    static unsigned segment;
    static unsigned phase_ms;
    static unsigned frame;
    ++milliseconds;
    if (++phase_ms == 3000u) {
        phase_ms = 0;
        frame = (frame + 1u) % 4u;
    }

    /* Release the previous pair before updating either output latch. */
#ifdef MPPT_CV19
    static int pair_active;
    if (pair_active) {
        gpio_mode(mppt_j9[display_pairs[segment][0] - 1u], 4u);
        gpio_mode(mppt_j9[display_pairs[segment][1] - 1u], 4u);
        pair_active = 0;
    } else
#endif
    for (unsigned i = 0; i < sizeof mppt_j9 / sizeof mppt_j9[0]; ++i) {
        gpio_mode(mppt_j9[i], 4u);
    }
    uint32_t segments = display_frames[frame];
#ifdef MPPT_CAN6
#if !defined(MPPT_STANDALONE13)
    if (echo_display) {
        if (milliseconds - echo_started < 3000u) {
            segments = echo_display;
        } else {
            echo_display = 0u;
        }
    }
#endif
#endif
    if (segments == 0u) {
        return; /* Wait for the first ADC readings. */
    }
    do {
        if (++segment == sizeof display_pairs / sizeof display_pairs[0]) {
            segment = 0;
        }
    } while (!(segments & BIT(segment)));

    mppt_pin high = mppt_j9[display_pairs[segment][0] - 1u];
    mppt_pin low = mppt_j9[display_pairs[segment][1] - 1u];
    REG32(gpio_base(high) + 0x10u) = BIT(high.bit) | BIT(low.bit + 16u);
    gpio_mode(low, 2u);
    gpio_mode(high, 2u);
#ifdef MPPT_CV19
    pair_active = 1;
#endif
}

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

#ifdef MPPT_BENCH_PROTECTION
#define RCC_CSR REG32(0x40021024u)
#define IWDG_KR REG32(0x40003000u)
#define ADC2_REG(offset) REG32(0x40012800u + (offset))
#ifdef MPPT_BENCH39
#include "limits39.h"
#ifdef MPPT_BENCH45
static struct guard45 u4guard;
#endif
#endif

enum {
    FAULT_TEMP = BIT(4),
    FAULT_OVERCURRENT = BIT(5),
    FAULT_CURRENT_SAMPLE = BIT(6),
    FAULT_RESET = BIT(7),
    /* Nominal PA2 gain 0.5 V/A, 3.3 V reference, thresholds above zero. */
#ifdef MPPT_BENCH39
    CURRENT_RELEASE_COUNTS = CC39-1,
    CURRENT_LIMIT_COUNTS = CC39,
    CURRENT_TRIP_COUNTS = CC39,
#else
    CURRENT_RELEASE_COUNTS = 124,
    CURRENT_LIMIT_COUNTS = 156,
    CURRENT_TRIP_COUNTS = 311,
#endif
};

static uint16_t current_zero, trip_current_raw;
static unsigned protection_flags, trip_temp_mask;
static uint32_t bench_can_protection[2];
static uint32_t bench_can_temperature[2];

/* 10k pull-up, NTC R25=10k, B=3435 K. ADC at -40 to 125 C in 5 C steps. */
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
#endif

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
#ifdef MPPT_BENCH_BATTERY_OUTPUT_10V
    /* PA0/PA1 use low-impedance voltage dividers. Keep other channels at 239.5 cycles. */
#ifdef MPPT_TIMING5
    ADC_SMPR2 = (ADC_SMPR2 & ~0x3fu) | 2u | (2u << 3); /* 13.5 cycles, PA0/PA1 only */
#else
    ADC_SMPR2 = (ADC_SMPR2 & ~0x3fu) | 4u | (4u << 3); /* 41.5 cycles each */
#endif
#endif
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

#ifndef MPPT_BENCH_PROTECTION
static void uart_putc(char ch)
{
    while (!(USART_SR & BIT(7))) {}
    USART_DR = (uint32_t)ch;
}

static void uart_puts(const char *text)
{
    while (*text) {
        uart_putc(*text++);
    }
}

static void uart_raw_value(uint16_t value)
{
    char digits[4];
    unsigned count = 0;
    do {
        digits[count++] = (char)('0' + value % 10u);
        value /= 10u;
    } while (value);
    while (count) {
        uart_putc(digits[--count]);
    }
}
#endif

#ifdef MPPT_BOOST_52V
static uint32_t can_last_ack_ms;
#ifdef MPPT_CAN4
static int can_ack_seen;
#ifdef MPPT_RESUME9
#ifndef MPPT_STANDALONE13
static int resume_requested;
#endif
static uint32_t link_report[2];
#ifdef MPPT_TRIAL10
static uint32_t trial_report[2];
#ifdef MPPT_MATCHED11
enum { LINK_VERSION = 11u };
static uint32_t matched_report[2];
#else
enum { LINK_VERSION = 10u };
#endif
#elif defined(MPPT_LIMIT12)
#ifdef MPPT_RESTORE15
#ifdef MPPT_CV16
#ifdef MPPT_CV17
#ifdef MPPT_CV22
#ifdef MPPT_CAL23
/* Single-point estimate. Control stays in raw feedback mV. */
#ifdef MPPT_CONTINUOUS24
#ifdef MPPT_STABLE25
#ifdef MPPT_FEEDBACK29
#ifdef MPPT_BENCH38
#include "load38.h"
#ifdef MPPT_BENCH51
enum { LINK_VERSION = 51u };
#elif defined(MPPT_BENCH50)
enum { LINK_VERSION = 50u };
#elif defined(MPPT_BENCH49)
enum { LINK_VERSION = 49u };
#elif defined(MPPT_BENCH48)
enum { LINK_VERSION = 48u };
#elif defined(MPPT_BENCH47)
enum { LINK_VERSION = 47u };
#elif defined(MPPT_BENCH46)
enum { LINK_VERSION = 46u };
#elif defined(MPPT_BENCH45)
enum { LINK_VERSION = 45u };
#elif defined(MPPT_BENCH44)
enum { LINK_VERSION = 44u };
#elif defined(MPPT_BENCH43)
enum { LINK_VERSION = 43u };
#elif defined(MPPT_BENCH42)
enum { LINK_VERSION = 42u };
#elif defined(MPPT_BENCH41)
enum { LINK_VERSION = 41u };
#elif defined(MPPT_BENCH40)
enum { LINK_VERSION = 40u };
#elif defined(MPPT_BENCH39)
enum { LINK_VERSION = 39u };
#else
enum { LINK_VERSION = 38u };
#endif
#elif defined(MPPT_BENCH37)
enum { LINK_VERSION = 37u };
#elif defined(MPPT_BENCH36)
enum { LINK_VERSION = 36u };
#elif defined(MPPT_BENCH35)
enum { LINK_VERSION = 35u };
#elif defined(MPPT_BENCH34)
enum { LINK_VERSION = 34u };
#else
enum { LINK_VERSION = 29u };
#endif
#elif defined(MPPT_LOAD28)
enum { LINK_VERSION = 28u };
#elif defined(MPPT_LOAD27)
enum { LINK_VERSION = 27u };
#elif defined(MPPT_BENCH33)
enum { LINK_VERSION = 33u };
#elif defined(MPPT_NOLOAD26)
enum { LINK_VERSION = 26u };
#else
enum { LINK_VERSION = 25u };
#endif
#ifdef MPPT_BENCH44
#include "target44.h"
#elif defined(MPPT_BENCH38)
enum { CAL_RAW = 52324u, CAL_METER = 51000u,
       CV_RESUME_MV = 52800u, CV_TARGET_MV = 52900u, RAW_TRIP = 53700u };
#else
enum { CAL_RAW = 52324u, CAL_METER = 51000u,
       CV_RESUME_MV = 53300u, CV_TARGET_MV = 53400u, RAW_TRIP = 53700u };
#endif
static unsigned cv_overvoltage;
#ifdef MPPT_FEEDBACK29
enum { CV_REF = (CV_TARGET_MV + CV_RESUME_MV) / 2u, DUTY_ONE = 65536u };
static uint32_t feedback_report[2], feedback_ms, density, residue;
static int integral;
static unsigned width_steps;
#ifdef MPPT_BENCH37
#include "duty37.h"
#endif

/* PI output is a fraction of eligible pulse slots, never gate duty.
 * Keep the per-sample voltage guard independent of the 1 ms PI update. */
static int feedback_drive(unsigned mv, unsigned now, unsigned limited)
{
    if (mv >= RAW_TRIP) cv_overvoltage = 1u;
    if (mv <= CV_RESUME_MV) cv_overvoltage = 0u;
    if (limited || cv_overvoltage) {
#ifdef MPPT_BENCH37
        duty_update37(mv,1);
#endif
        integral = 0;
        density = residue = width_steps = 0u;
        return 0;
    }
#ifndef MPPT_BENCH38
    if (mv < 10000u) width_steps = 0u;
#endif
    if (now != feedback_ms) {
        feedback_ms = now;
#ifdef MPPT_BENCH37
        duty_update37(mv,width_steps<150u);
#endif
        int error = (int)CV_REF - (int)mv;
#ifdef MPPT_BENCH34
        /* 10 steps per timer tick. Increase only with persistent error
         * and fully occupied slots. Release faster on approach to CV. */
#ifdef MPPT_BENCH38
        if (error > 300 && density == DUTY_ONE) {
#else
        if (mv >= 10000u && error > 300 && density == DUTY_ONE) {
#endif
            if (width_steps < 150u) ++width_steps;
        } else if (error <= 100 || density < DUTY_ONE / 2u) {
            width_steps = width_steps > 4u ? width_steps - 4u : 0u;
        }
#else
        if (mv >= 10000u && width_steps < 60u) ++width_steps;
#endif
        int p = error * 128;
        int demand = p + integral;
        if ((error > 0 && demand < (int)DUTY_ONE) || (error < 0 && demand > 0)) {
            integral += error * 4;
            if (integral < 0) integral = 0;
            if (integral > (int)DUTY_ONE) integral = DUTY_ONE;
        }
        demand = p + integral;
        density = demand <= 0 ? 0u : demand >= (int)DUTY_ONE ? DUTY_ONE : (unsigned)demand;
    }
    if (mv >= CV_TARGET_MV) return 0;
    if (density == DUTY_ONE) return 1;
    residue += density;
    if (residue < DUTY_ONE) return 0;
    residue -= DUTY_ONE;
    return 1;
}
#else
static int cv_drive(unsigned mv, int running)
{
    if (mv >= RAW_TRIP) cv_overvoltage = 1u;
    if (mv <= CV_RESUME_MV) {
        cv_overvoltage = 0u;
        return 1;
    }
    return running && !cv_overvoltage && mv < CV_TARGET_MV;
}
#endif
#else
enum { LINK_VERSION = 24u, CAL_RAW = 51883u, CAL_METER = 51200u,
       CV_RESUME_MV = 52400u, CV_TARGET_MV = 53000u, RAW_TRIP = 53300u };
#endif
_Static_assert(CV_RESUME_MV < CV_TARGET_MV, "Invalid CV band");
#else
enum { LINK_VERSION = 23u, CAL_RAW = 51883u, CAL_METER = 51200u,
       CV_CENTER = (52000u * CAL_RAW + CAL_METER / 2u) / CAL_METER,
       CV_TARGET_MV = CV_CENTER + 50u, RAW_TRIP = 53000u };
#endif
_Static_assert(CV_TARGET_MV + 250u <= RAW_TRIP, "Insufficient trip margin");
static uint32_t cal_report[2];
static unsigned calibrated_mv(unsigned raw)
{
    if (raw > 65535u) raw = 65535u;
    return (raw * CAL_METER + CAL_RAW / 2u) / CAL_RAW;
}
#else
enum { LINK_VERSION = 22u, CV_TARGET_MV = 52000u };
#endif
/* Fixed board configuration, independent of measured output current. */
enum { L2_ISAT_CONFIG_MA = 3800u };
#ifdef MPPT_BENCH40
/* Diagnostic estimate at the PV window endpoint, not a control threshold. */
enum { RISE_BUDGET_MA = ((TOP37+PREFIX37)*31000u+359u)/360u, CV_MAX_TICKS = 32u };
#elif defined(MPPT_BENCH37)
enum { RISE_BUDGET_MA = 2750u, CV_MAX_TICKS = 32u };
#elif defined(MPPT_BENCH34)
enum { RISE_BUDGET_MA = 2200u, CV_MAX_TICKS = 32u };
#elif defined(MPPT_NOLOAD26)
enum { RISE_BUDGET_MA = L2_ISAT_CONFIG_MA * 42u / 100u, CV_MAX_TICKS = 23u };
#else
enum { RISE_BUDGET_MA = L2_ISAT_CONFIG_MA * 4u / 10u, CV_MAX_TICKS = 22u };
#endif
static uint32_t cv_status;
#ifdef MPPT_STABLE25
static unsigned cv_ticks = 17u, cv_limited;
_Static_assert(24750u * CV_MAX_TICKS <= RISE_BUDGET_MA * 360u, "Rise budget exceeded");
static void cv_select(unsigned valid)
{
    cv_ticks = valid && !cv_limited ? CV_MAX_TICKS : 17u;
    cv_limited = 0u;
    cv_status = cv_ticks | (!valid << 17) | (cv_overvoltage << 18);
}
#else
static unsigned cv_ticks = 17u, cv_windows, cv_base, cv_hold, cv_limited;

/* Called once per 500 ms telemetry interval. Keep hysteretic regulation
 * independent of this slower width selection. Never chase a lost load path. */
static void cv_adjust(unsigned valid, unsigned full, unsigned mv, unsigned peak)
{
    if (!valid || cv_limited || mv < 42000u) {
        cv_ticks = 17u;
        cv_windows = cv_base = cv_limited = 0u;
    } else if (!full || peak >= CV_TARGET_MV || cv_hold) {
        cv_windows = 0u;
    } else if (++cv_windows >= 8u) {
        cv_windows = 0u;
        if (cv_base && mv < cv_base + 200u) {
            cv_hold = 1u;
            if (cv_ticks > 17u) --cv_ticks;
        } else if (cv_ticks < 22u) {
            cv_base = mv;
            ++cv_ticks;
        }
    }
    cv_status = cv_ticks | (cv_windows << 8) | (cv_hold << 16) | (!valid << 17);
}
#endif
#elif defined(MPPT_WIDTH21)
enum { LINK_VERSION = 21u, CV_TARGET_MV = 52000u };
enum { WIDTH_WAIT, WIDTH_RUN, WIDTH_DONE, WIDTH_ABORT };
static unsigned width_state, width_start, width_base, width_last, width_max, width_used;
static uint32_t width_log[2];

static void width_window(unsigned now, unsigned ok, unsigned mv, unsigned high)
{
    if (width_state == WIDTH_WAIT && now >= 12000u) {
        if (now > 20000u) width_state = WIDTH_ABORT;
        else if (ok && mv >= 42000u && mv < 46000u && high < 47000u) {
            width_start = now;
            width_base = mv;
            width_state = WIDTH_RUN;
        }
    } else if (width_state == WIDTH_RUN) {
        width_last = mv;
        if (high > width_max) width_max = high;
        if (!ok || !width_used || high >= 48000u || mv < 40000u || mv >= 48000u)
            width_state = WIDTH_ABORT;
        else if (now - width_start >= 4950u) width_state = WIDTH_DONE;
    }
    width_log[0] = width_state | (width_used << 8) | (width_base << 16);
    width_log[1] = width_last | (width_max << 16);
}
#elif defined(MPPT_CV20)
enum { LINK_VERSION = 20u, CV_TARGET_MV = 52000u };
#elif defined(MPPT_CV19)
enum { LINK_VERSION = 19u, CV_TARGET_MV = 46000u };
#elif defined(MPPT_CV18)
enum { LINK_VERSION = 18u, CV_TARGET_MV = 46000u };
#else
enum { LINK_VERSION = 17u, CV_TARGET_MV = 46000u };
#endif
static uint32_t cv_report[2];
/* Eight consecutive active half-second windows. Zero until complete. */
static void cv_record(unsigned active, unsigned mv, unsigned lo, unsigned hi, unsigned held)
{
    static unsigned count, sum, minimum, maximum, skipped;
    if (!active || hi > CV_TARGET_MV + 1000u || mv > CV_TARGET_MV + 1000u || lo > hi) {
        count = cv_report[0] = cv_report[1] = 0u;
        return;
    }
    if (!count) {
        minimum = lo;
        maximum = hi;
        sum = skipped = 0u;
    }
    if (lo < minimum) minimum = lo;
    if (hi > maximum) maximum = hi;
    sum += mv;
    skipped += held;
    if (++count == 8u) {
        cv_report[0] = minimum | (maximum << 16);
        cv_report[1] = ((sum + 4u) / 8u) | ((skipped > 65535u ? 65535u : skipped) << 16);
        count = 0u;
    }
}
#else
enum { LINK_VERSION = 16u, CV_TARGET_MV = 44000u };
#endif
static unsigned repeat_report, held_samples;
#else
enum { LINK_VERSION = 15u };
#endif
static unsigned low_mv = 65535u, high_mv, range_report;
#elif defined(MPPT_STEP14)
enum { LINK_VERSION = 14u };
#elif defined(MPPT_STANDALONE13)
enum { LINK_VERSION = 13u };
#else
enum { LINK_VERSION = 12u };
#endif
static uint32_t limit_report[2];
static unsigned limit_mv, limit_ticks, limit_ma, limit_max_ma;

/* Model only: 45 uH, 1 V allowance, 8 ticks/us. Not a peak-current trip. */
#ifdef MPPT_CV16
static unsigned limit_request(unsigned mv, unsigned bat)
#else
static unsigned limit_request(unsigned mv)
#endif
{
#ifdef MPPT_BENCH39
    if (input39(mv)) return 0u;
#else
    if (mv < 20000u || mv > 26000u) return 0u;
#endif
#ifdef MPPT_CV16
    /* Only allow the V10/V11 width inside the nominal bench window.
     * 24750 mV * 17 / 360 <= 1169 mA modeled rise. */
    unsigned ticks = mv <= 23750u ? 16u : (mv <= 25400u ? 15u : 14u);
#ifdef MPPT_LOAD28
    /* Retain the PV, thermal and current constraints on every request. */
#ifdef MPPT_BENCH39
    if (bat < CV_TARGET_MV) {
#elif defined(MPPT_BENCH38)
    if (mv >= 23000u && mv <= 23750u && bat < CV_TARGET_MV) {
#else
    if (mv >= 23000u && mv <= 23750u && bat >= 10000u && bat < CV_TARGET_MV) {
#endif
#ifdef MPPT_FEEDBACK29
        unsigned allowed = 17u + width_steps / 10u;
#ifdef MPPT_BENCH34
        /* Keep discharge margin on a falling output and near startup. */
#ifdef MPPT_BENCH38
        unsigned recovery = recovery38(bat);
#else
        unsigned recovery = 17u + (bat - 10000u) / 300u;
#endif
        if (allowed > recovery) allowed = recovery;
        if (allowed > CV_MAX_TICKS) allowed = CV_MAX_TICKS;
#endif
#else
        unsigned allowed = bat >= 16000u ? CV_MAX_TICKS : 17u + (bat - 10000u) / 1000u;
#endif
        ticks = cv_limited ? 17u : (allowed < cv_ticks ? allowed : cv_ticks);
    }
#else
    if (mv >= 23000u && mv <= 23750u && bat >= 40000u && bat < CV_TARGET_MV)
        ticks = 17u;
#ifdef MPPT_CV22
    if (ticks == 17u && bat >= 42000u && !cv_limited) {
        ticks = cv_ticks;
#ifdef MPPT_NOLOAD26
        /* Retain V25 startup energy. Only use the extra tick near the CV band. */
        if (bat < 50000u && ticks > 22u) ticks = 22u;
#endif
#ifndef MPPT_STABLE25
        unsigned budget = (RISE_BUDGET_MA * 360u) / (mv + 1000u);
        if (ticks > budget) ticks = budget;
#endif
    }
#elif defined(MPPT_WIDTH21)
    if (width_state == WIDTH_RUN && ticks == 17u && bat < 48000u &&
        milliseconds - width_start < 5000u) ticks = 18u;
#endif
#endif
    if (mv == limit_mv && ticks == limit_ticks) return ticks;
#else
#if defined(MPPT_STEP14) || defined(MPPT_RESTORE15)
    if (mv == limit_mv) return limit_ticks;
#endif
#ifdef MPPT_RESTORE15
    /* 1100 mA modeled rise, still capped at V9's 16 ticks. */
    unsigned ticks = 396000u / (mv + 1000u);
#else
    unsigned ticks = 360000u / (mv + 1000u);
#endif
    if (ticks > 16u) ticks = 16u;
#endif
    limit_mv = mv;
    limit_ticks = ticks;
    limit_ma = ((mv + 1000u) * ticks + 359u) / 360u;
#ifndef MPPT_BENCH39
    if (limit_ma > limit_max_ma) limit_max_ma = limit_ma;
#endif
    return ticks;
}
#else
#ifdef MPPT_SHADOW30
#if defined(MPPT_SCOPE32)
enum { LINK_VERSION = 32u };
#elif defined(MPPT_SCOPE31)
enum { LINK_VERSION = 31u };
#else
enum { LINK_VERSION = 30u };
#endif
#else
enum { LINK_VERSION = 9u };
#endif
#endif

#ifndef MPPT_STANDALONE13
static int resume_allowed(int inhibited, unsigned fault, unsigned flags,
                          uint32_t ack_age, uint32_t locked_ms)
{
    return inhibited && !fault && (flags & 7u) == 1u && can_ack_seen &&
           ack_age < 750u && locked_ms >= 1000u;
}
#endif
#endif
#endif
static uint32_t can_mailbox_start;
static unsigned can_tx_error;
static uint32_t can_wait_ms = 100u;
#else
enum { can_wait_ms = 100u };
#endif

static int can_wait(uintptr_t offset, uint32_t mask, uint32_t expected)
{
    uint32_t start = milliseconds;
    while ((CAN_REG(offset) & mask) != expected) {
        service44();
        if ((uint32_t)(milliseconds - start) >= can_wait_ms) {
            return 0;
        }
    }
    return 1;
}

/* Returns the C0x display code, or zero when the controller is ready. */
static unsigned can_init(void)
{
    /* Hold TXD recessive until the CAN peripheral is configured. */
    REG32(gpio_base(mppt_can_tx) + 0x10u) = BIT(mppt_can_tx.bit);
    gpio_mode(mppt_can_tx, 2u);
    RCC_APB1ENR |= BIT(25);
    (void)RCC_APB1ENR;
    CAN_REG(0x000) = BIT(0); /* MCR: request initialization, exit sleep */
    if (!can_wait(0x004, BIT(0), BIT(0))) {
        return 5;
    }

    /* BTR: normal mode, 8 MHz / (4 * (1 + 12 + 3)) = 125 kbit/s. */
    CAN_REG(0x01c) = (2u << 20) | (11u << 16) | 3u;
#ifdef MPPT_BOOST_52V
    CAN_REG(0x01c) |= 2u << 24; /* SJW 3 tq, retain 125 kbit/s and sample point. */
#endif
    CAN_REG(0x200) |= BIT(0);     /* FMR: filter initialization */
    CAN_REG(0x21c) &= ~BIT(0);    /* FA1R: disable bank 0 for configuration */
    CAN_REG(0x204) &= ~BIT(0);    /* FM1R: mask mode */
    CAN_REG(0x20c) |= BIT(0);     /* FS1R: 32-bit filter */
    CAN_REG(0x214) &= ~BIT(0);    /* FFA1R: route to FIFO 0 */
    const uint32_t id = 0x321u << 21;
    CAN_REG(0x240) = id;
#ifdef MPPT_RESUME9
    CAN_REG(0x244) = (0x7fdu << 21) | BIT(2) | BIT(1); /* 321 and 323 */
#else
    CAN_REG(0x244) = (0x7ffu << 21) | BIT(2) | BIT(1);
#endif
    CAN_REG(0x21c) |= BIT(0);
    CAN_REG(0x200) &= ~BIT(0);

#ifdef MPPT_CAN4
    REG32(gpio_base(mppt_can_rx) + 0x10u) = BIT(mppt_can_rx.bit);
    gpio_mode(mppt_can_rx, 8u); /* Pull RX recessive during transceiver startup. */
#else
    gpio_mode(mppt_can_rx, 4u);
#endif
    gpio_mode(mppt_can_tx, 10u);
#ifdef MPPT_CAN4
    CAN_REG(0x000) = BIT(6); /* ABOM and hardware retransmission */
#else
    CAN_REG(0x000) = BIT(6) | BIT(4); /* Auto bus-off recovery, no retransmit. */
#endif
    if (can_wait(0x004, BIT(0), 0)) {
        return 0;
    }
    /* bxCAN needs recessive bus bits on RX to synchronize. */
    uint32_t rx = REG32(gpio_base(mppt_can_rx) + 0x08u);
    return (rx & BIT(mppt_can_rx.bit)) ? 7u : 6u;
}

static void can_send(uint32_t id, uint32_t length, uint32_t low, uint32_t high)
{
#ifdef MPPT_BOOST_52V
    can_mailbox_start = milliseconds;
#endif
    CAN_REG(0x184) = length;
    CAN_REG(0x188) = low;
    CAN_REG(0x18c) = high;
    CAN_REG(0x180) = (id << 21) | BIT(0);
}

#ifdef MPPT_BENCH_LOW_VOLTAGE_REGULATION
#ifdef MPPT_BENCH50
static unsigned snap50[2];
#endif
static unsigned bench_can_pending;
#ifdef MPPT_BOOST_STEP
static uint32_t boost_report;
#ifdef MPPT_TIMING5
static uint32_t timing_report[2];
#ifdef MPPT_BENCH33
#if !defined(MPPT_NOLOAD26) || defined(MPPT_SHADOW30) || defined(MPPT_BENCH_CAN_TELEMETRY_ONLY)
#error Bench33 requires active V26
#endif
static uint32_t pulse33[2];
#endif
static uint16_t completed_pulses;
#ifdef MPPT_BENCH35
#include "packet35.h"
static unsigned report35, slots35, issued35;
#ifdef MPPT_BENCH42
static unsigned diag42[2];
#endif
#ifdef MPPT_BENCH36
static unsigned diag36[2], checks36, short36, reasons36, peak36;
#ifdef MPPT_BENCH37
static unsigned diag37[2];
#endif
#endif
#endif
#ifdef MPPT_WIDTH8
static uint32_t width_report[3][2];
static unsigned width_results;
#endif
#ifdef MPPT_ENERGY7
static enum { ENERGY_WAIT, ENERGY_COAST, ENERGY_RECOVER, ENERGY_DONE, ENERGY_ABORT } energy_phase;
static uint32_t energy_report[2];

/* One pair of equal 500 ms windows, using the existing telemetry clock. */
static void energy_sample(uint32_t elapsed, uint32_t mv, unsigned phase)
{
    if (energy_phase == ENERGY_DONE || energy_phase == ENERGY_ABORT) return;
    if (phase == 4u || phase == 5u || (protection_flags & BIT(1))) {
        energy_phase = ENERGY_ABORT;
    } else if (energy_phase == ENERGY_WAIT) {
        if (phase == 1u && elapsed >= 12000u && mv >= 40000u && mv < 51700u) {
            energy_report[0] = mv;
            energy_phase = ENERGY_COAST;
        }
    } else if (energy_phase == ENERGY_COAST) {
        if (completed_pulses != 0u || mv < 35000u) {
            energy_phase = ENERGY_ABORT;
            return;
        }
        energy_report[0] |= mv << 16;
        energy_phase = ENERGY_RECOVER;
    } else {
        energy_report[1] = mv | ((uint32_t)completed_pulses << 16);
        energy_phase = ENERGY_DONE;
    }
}
#endif
#endif

static uint16_t boost_interval_us(uint32_t bat_mv)
{
#ifdef MPPT_LOAD27
    /* V26 settled at 4.48 V with 1.25 kohm at cold start. Raise the
     * request rate as BAT builds up, retaining long off-time near zero.
     * A falling BAT immediately selects the slower band again. */
    if (bat_mv < 2000u) return 1000u;
    if (bat_mv < 3000u) return 500u;
    if (bat_mv < 4000u) return 250u;
    if (bat_mv < 5000u) return 125u;
#else
    if (bat_mv < 5000u) return 1000u;
#endif
#ifdef MPPT_MATCHED11
    return 100u;
#elif defined(MPPT_FEEDBACK29)
    return bat_mv < 16000u ? 100u : 75u;
#elif defined(MPPT_LOAD28)
    if (bat_mv < 16000u) return 100u;
    return bat_mv < 50000u ? 80u : 75u;
#else
    if (bat_mv < 35000u) return 100u;
#ifndef MPPT_STEP14
    if (bat_mv < 40000u) return 90u;
#endif
#ifdef MPPT_STABLE25
    if (bat_mv >= 50000u) return 75u;
#endif
    return 80u;
#endif
}
#endif
static uint32_t bench_can_voltage[2];
static uint32_t bench_can_status[2];
static uint32_t bench_can_thermistors[2];
#endif

static void can_poll(void)
{
    static uint32_t last_heartbeat;
#ifndef MPPT_DISPLAY_BATTERY_CURRENT
    static int tx_ok;
    /* C00 waiting, C02 no ACK, C03 other TX error, C04 TX acknowledged. */
    const uint32_t code_prefix = 0x39u | (0x3fu << 8);
#endif
    uint32_t status = CAN_REG(0x008);
    if (status & BIT(0)) {
#ifdef MPPT_BOOST_52V
        if (status & BIT(1)) {
            can_last_ack_ms = milliseconds;
#ifdef MPPT_CAN6
            if (echo_pending) {
                echo_display = 0x4fu | (0x5bu << 8) | (0x5bu << 16); /* 322 */
            }
#endif
#ifdef MPPT_CAN4
            can_ack_seen = 1;
#endif
            can_tx_error = 0u;
        } else {
            can_tx_error = ((CAN_REG(0x018) >> 4) & 7u) == 3u ? 2u : 3u;
        }
#endif
#ifndef MPPT_DISPLAY_BATTERY_CURRENT
        if (status & BIT(1)) {
            tx_ok = 1;
        }
        unsigned error = (CAN_REG(0x018) >> 4) & 7u;
        uint32_t digit = tx_ok ? 0x66u : (error == 3u ? 0x5bu : 0x4fu);
        display_frames[2] = code_prefix | (digit << 16);
#endif
#ifdef MPPT_CAN6
        echo_pending = 0;
#endif
        CAN_REG(0x008) = BIT(0); /* Clear mailbox completion. */
    }
    if (!(status & BIT(26))) { /* Mailbox 0 must be empty. */
#ifdef MPPT_CAN6
        /* A blocked transmitter must not hide a received test frame. */
#ifdef MPPT_RESUME9
        if ((CAN_REG(0x00c) & 3u) && (CAN_REG(0x1b0) >> 21) == 0x321u) {
#else
        if (CAN_REG(0x00c) & 3u) {
#endif
            echo_started = milliseconds;
            echo_display = 0x4fu | (0x5bu << 8) | (0x06u << 16);
        }
#endif
        return;
    }
    uint32_t now = milliseconds;
    if ((uint32_t)(now - last_heartbeat) >= 1000u) {
        last_heartbeat = now;
        can_send(0x123u, 4u, 0x44332211u, 0u);
    } else if (CAN_REG(0x00c) & 3u) {
#ifdef MPPT_RESUME9
        uint32_t rx_id = CAN_REG(0x1b0) >> 21;
#endif
        uint32_t length = CAN_REG(0x1b4) & 15u;
        uint32_t low = CAN_REG(0x1b8);
        uint32_t high = CAN_REG(0x1bc);
        CAN_REG(0x00c) = BIT(5); /* Release FIFO 0 entry. */
#ifdef MPPT_RESUME9
        if (rx_id == 0x323u) {
#ifndef MPPT_STANDALONE13
            resume_requested = length == 4u && low == 0x5aa50952u;
#endif
            return;
        }
#endif
#ifdef MPPT_CAN6
        echo_started = now;
        echo_display = 0x4fu | (0x5bu << 8) | (0x06u << 16); /* 321 */
        echo_pending = 1;
#endif
        can_send(0x322u, length > 8u ? 8u : length, low, high);
#ifdef MPPT_BENCH_LOW_VOLTAGE_REGULATION
    } else if (bench_can_pending & BIT(0)) {
        can_send(0x124u, 8u, bench_can_voltage[0], bench_can_voltage[1]);
        bench_can_pending &= ~BIT(0);
    } else if (bench_can_pending & BIT(1)) {
        can_send(0x125u, 8u, bench_can_status[0], bench_can_status[1]);
        bench_can_pending &= ~BIT(1);
    } else if (bench_can_pending & BIT(2)) {
        can_send(0x126u, 8u, bench_can_thermistors[0], bench_can_thermistors[1]);
        bench_can_pending &= ~BIT(2);
#ifdef MPPT_BENCH_PROTECTION
    } else if (bench_can_pending & BIT(3)) {
        can_send(0x127u, 8u, bench_can_protection[0], bench_can_protection[1]);
        bench_can_pending &= ~BIT(3);
    } else if (bench_can_pending & BIT(4)) {
        can_send(0x128u, 6u, bench_can_temperature[0], bench_can_temperature[1]);
        bench_can_pending &= ~BIT(4);
#ifdef MPPT_BOOST_STEP
    } else if (bench_can_pending & BIT(5)) {
        can_send(0x129u, 4u, boost_report, 0u);
        bench_can_pending &= ~BIT(5);
#ifdef MPPT_TIMING5
    } else if (bench_can_pending & BIT(6)) {
        can_send(0x12au, 8u, timing_report[0], timing_report[1]);
        bench_can_pending &= ~BIT(6);
#ifdef MPPT_RESUME9
    } else if (bench_can_pending & BIT(7)) {
        can_send(0x12fu, 8u, link_report[0], link_report[1]);
        bench_can_pending &= ~BIT(7);
#ifdef MPPT_SHADOW30
    } else if (bench_can_pending & BIT(8)) {
        can_send(0x13au, 8u, model_report[0], model_report[1]);
        bench_can_pending &= ~BIT(8);
    } else if (bench_can_pending & BIT(9)) {
        can_send(0x13bu, 8u, model_report[2], model_report[3]);
        bench_can_pending &= ~BIT(9);
#endif
#ifdef MPPT_LIMIT12
    } else if (bench_can_pending & BIT(8)) {
        can_send(0x132u, 8u, limit_report[0], limit_report[1]);
        bench_can_pending &= ~BIT(8);
#ifdef MPPT_RESTORE15
    } else if (bench_can_pending & BIT(9)) {
        can_send(0x133u, 4u, range_report, 0u);
        bench_can_pending &= ~BIT(9);
#ifdef MPPT_CV16
    } else if (bench_can_pending & BIT(10)) {
        can_send(0x134u, 8u, repeat_report, held_samples);
        bench_can_pending &= ~BIT(10);
#ifdef MPPT_CV17
    } else if (bench_can_pending & BIT(11)) {
        can_send(0x135u, 8u, cv_report[0], cv_report[1]);
        bench_can_pending &= ~BIT(11);
#ifdef MPPT_CV22
    } else if (bench_can_pending & BIT(12)) {
        can_send(0x137u, 8u, cv_status, L2_ISAT_CONFIG_MA | (RISE_BUDGET_MA << 16));
        bench_can_pending &= ~BIT(12);
#ifdef MPPT_CAL23
    } else if (bench_can_pending & BIT(13)) {
        can_send(0x138u, 8u, cal_report[0], cal_report[1]);
        bench_can_pending &= ~BIT(13);
#ifdef MPPT_BENCH33
    } else if (bench_can_pending & BIT(15)) {
        can_send(0x13bu, 8u, pulse33[0], pulse33[1]);
        bench_can_pending &= ~BIT(15);
#ifdef MPPT_BENCH35
    } else if (bench_can_pending & BIT(16)) {
        can_send(0x13cu, 8u, report35, slots35);
        bench_can_pending &= ~BIT(16);
#ifdef MPPT_BENCH36
    } else if (bench_can_pending & BIT(17)) {
        can_send(0x13du, 8u, diag36[0], diag36[1]);
        bench_can_pending &= ~BIT(17);
#ifdef MPPT_BENCH37
    } else if (bench_can_pending & BIT(18)) {
        can_send(0x13eu, 8u, diag37[0], diag37[1]);
        bench_can_pending &= ~BIT(18);
#ifdef MPPT_BENCH38
    } else if (bench_can_pending & BIT(19)) {
        can_send(0x13fu, 8u, diag38[0], diag38[1]);
        bench_can_pending &= ~BIT(19);
#ifdef MPPT_BENCH39
    } else if (bench_can_pending & BIT(20)) {
        can_send(0x140u,8u,diag39[0],diag39[1]);
        bench_can_pending &= ~BIT(20);
#ifdef MPPT_BENCH42
    } else if (bench_can_pending & BIT(21)) {
        can_send(0x141u,8u,diag42[0],diag42[1]);
        bench_can_pending &= ~BIT(21);
#ifdef MPPT_BENCH45
    } else if (bench_can_pending & BIT(22)) {
        can_send(0x142u,8u,u4guard.code | (u4guard.overlap<<8) |
            (u4guard.pv<<16), (u4guard.bat&65535u) | (u4guard.raw<<16));
        bench_can_pending &= ~BIT(22);
#ifdef MPPT_BENCH46
    } else if (bench_can_pending & BIT(23)) {
        can_send(0x143u,8u,(load.start_mv&65535u) | (load.end_mv<<16),
            load.votes | (load.result<<8) | (load.samples<<16) | (load.state<<24));
        bench_can_pending &= ~BIT(23);
#ifdef MPPT_BENCH48
    } else if (bench_can_pending & BIT(24)) {
        can_send(0x144u,8u,pv48.ma | (pv48.state<<16) | (pv48.cap<<24),pv48.power);
        bench_can_pending &= ~BIT(24);
    } else if (bench_can_pending & BIT(25)) {
        can_send(0x145u,8u,pv48.floor | (pv48.ceiling<<16) | ((pv48.dir>0)<<24),
                 diag42[0]);
        bench_can_pending &= ~BIT(25);
#ifdef MPPT_BENCH50
    } else if (bench_can_pending & BIT(26)) {
        can_send(0x146u,8u,snap50[0],snap50[1]);
        bench_can_pending &= ~BIT(26);
#endif
#endif
#endif
#endif
#endif
#endif
#endif
#endif
#endif
#endif
#endif
#ifdef MPPT_FEEDBACK29
    } else if (bench_can_pending & BIT(14)) {
        can_send(0x139u, 8u, feedback_report[0], feedback_report[1]);
        bench_can_pending &= ~BIT(14);
#endif
#endif
#endif
#ifdef MPPT_WIDTH21
    } else if (bench_can_pending & BIT(12)) {
        can_send(0x136u, 8u, width_log[0], width_log[1]);
        bench_can_pending &= ~BIT(12);
#endif
#endif
#endif
#endif
#endif
#ifdef MPPT_TRIAL10
    } else if (bench_can_pending & BIT(8)) {
        can_send(0x130u, 8u, trial_report[0], trial_report[1]);
        bench_can_pending &= ~BIT(8);
#ifdef MPPT_MATCHED11
    } else if (bench_can_pending & BIT(9)) {
        can_send(0x131u, 8u, matched_report[0], matched_report[1]);
        bench_can_pending &= ~BIT(9);
#endif
#endif
#endif
#ifdef MPPT_WIDTH8
    } else if (bench_can_pending & (BIT(7) | BIT(8) | BIT(9))) {
        unsigned index = __builtin_ctz(bench_can_pending) - 7u;
        can_send(0x12cu + index, 8u, width_report[index][0], width_report[index][1]);
        bench_can_pending &= ~BIT(7u + index);
#endif
#ifdef MPPT_ENERGY7
    } else if (bench_can_pending & BIT(7)) {
        can_send(0x12bu, 8u, energy_report[0], energy_report[1]);
        bench_can_pending &= ~BIT(7);
#endif
#endif
#endif
#endif
#endif
    }
}

/* Bench supervision only. These sampled limits do not drive the bridge. */
#ifndef MPPT_BENCH_PROTECTION
static const char *charge_status(uint32_t pv_mv, uint32_t bat_mv, uint32_t bat_raw)
{
    if (bat_raw == 4095u || bat_mv >= 55000u) {
        return "OVERVOLTAGE";
    }
    if (bat_mv >= 52000u) {
        return "TARGET_REACHED";
    }
    if (bat_mv < 36000u) {
        return "BAT_BELOW_WINDOW";
    }
    if (pv_mv < 20000u || pv_mv > 30000u) {
        return "PV_OUTSIDE_BENCH_WINDOW";
    }
    return "LOCKED";
}
#endif

#ifdef MPPT_BENCH_FIRST_TRANSFER
#ifdef MPPT_BOOST_52V
#define TIM3_REG(offset) REG32(0x40000400u + (offset))
#ifdef MPPT_BENCH36
#include "packet36.h"
#ifdef MPPT_BENCH37
#include "timer37.h"
#ifdef MPPT_BENCH42
#include "pwm42.h"
#include "drive42.h"
#ifdef MPPT_BENCH44
/* Cooperative feedback between slow ADC reads and during CAN recovery.
 * Only a complete, fresh PV/BAT/current set may renew the PWM deadline. */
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
    if (input39(pv) || !use43(pv,bat,1) || bat>=RAW_TRIP ||
        counts>=CC39 || load.state!=DRIVE38 || load.fold) {
        inhibit42();
        if (bat>=RAW_TRIP) cv_overvoltage=1;
        if (counts>=CC39) seen39=load.fold=1;
        reset42();
        return;
    }
    unsigned span=demand42(pv,bat,counts,thermal39);
    if (live42 && !trip42) commit42(span);
}
#endif
#endif
#endif
#endif

#ifdef MPPT_TRIAL10
enum trial_state { TRIAL_WAIT, TRIAL_ACTIVE, TRIAL_DONE, TRIAL_ABORT };
static enum trial_state trial_state;
static uint32_t trial_start_ms;
#ifdef MPPT_MATCHED11
/* Keep a common time grid for small polling delays. Resync after long
 * delays rather than trying to make up missed pulses. */
static uint16_t advance_slot(uint16_t last, uint16_t now, uint16_t interval)
{
    uint16_t delay = (uint16_t)(now - last);
    if (interval == 100u && delay <= 110u) return (uint16_t)(last + interval);
    return now;
}

static void matched_sample(unsigned phase, uint16_t mv)
{
    static uint16_t counts[4], volts[4];
    static unsigned windows;
    static enum trial_state previous_state;
    if (trial_state == TRIAL_DONE || trial_state == TRIAL_ABORT) return;
    if (trial_state != previous_state) {
        windows = 0u;
        previous_state = trial_state;
    }
    if (phase != 1u || !completed_pulses) {
        windows = 0u;
        return;
    }
    unsigned index = windows++ % 4u;
    counts[index] = completed_pulses;
    volts[index] = mv;
    if (windows >= 4u) {
        uint32_t total = 0, sum_mv = 0;
        for (unsigned i = 0; i < 4; ++i) {
            total += counts[i];
            sum_mv += volts[i];
        }
        matched_report[trial_state == TRIAL_ACTIVE] = total | (((sum_mv + 2u) / 4u) << 16);
    }
}
#endif

/* One extra 8 MHz tick only in the measured light-load operating region.
 * 24.2 V * 2.125 us stays below the V9 design envelope of 26 V * 2 us.
 * This bounds nominal volt-seconds, not saturation or instantaneous current. */
static int trial_window(uint32_t pv, uint32_t bat)
{
    return pv >= 23000u && pv <= 24200u && bat >= 40000u && bat < 47000u;
}

static void trial_stop(enum trial_state result)
{
    TIM3_REG(0x2c) = 31u;
    trial_state = result;
}

static void trial_sample(uint32_t now, uint32_t elapsed, unsigned phase,
                         uint32_t pv, uint32_t bat)
{
    static uint16_t baseline_mv, final_mv, baseline_count, final_count;
    if (trial_state == TRIAL_WAIT && phase == 1u && elapsed >= 12000u &&
        bat >= 41500u && bat <= 44000u && trial_window(pv, bat) && completed_pulses) {
        baseline_mv = bat;
        baseline_count = completed_pulses;
        trial_start_ms = now;
#ifdef MPPT_MATCHED11
        TIM3_REG(0x2c) = 32u; /* Idle between telemetry windows. */
#endif
        trial_state = TRIAL_ACTIVE;
    } else if (trial_state == TRIAL_ACTIVE) {
        if (phase != 1u || !trial_window(pv, bat) || !completed_pulses) {
            trial_stop(TRIAL_ABORT);
        } else {
            final_mv = bat;
            final_count = completed_pulses;
            /* Allow telemetry jitter at the tenth 500 ms boundary. */
            if (now - trial_start_ms >= 4950u) trial_stop(TRIAL_DONE);
        }
    }
    /* Counts are below 8192 for the minimum 80 us slot in half a second. */
    trial_report[0] = baseline_mv | ((uint32_t)final_mv << 16);
    trial_report[1] = baseline_count | ((uint32_t)final_count << 16) |
                      ((uint32_t)trial_state << 30);
}
#endif

#ifdef MPPT_WIDTH8
/* Called after the slow ADC scan, when the one-shot is idle. PWM2 starts
 * at count 16 on both channels. Only the common end time changes. */
static void width_sample(uint32_t elapsed, uint32_t mv, unsigned phase)
{
    static const uint8_t ticks[] = {14, 15, 16};
    static unsigned windows;
    static uint32_t start_mv, previous_mv;
    static int aborted;
    if (aborted || width_results == 3u) return;
    if (phase == 4u || phase == 5u || (protection_flags & BIT(1))) {
        aborted = 1;
        return;
    }
    if (!windows) {
        if (phase != 1u || elapsed < 12000u || mv < 40000u || mv >= 51700u) return;
    } else {
        if (mv < 35000u || phase != 1u || !completed_pulses) {
            aborted = 1;
            return;
        }
        if (--windows) {
            previous_mv = mv;
            return;
        }
        width_report[width_results][0] = start_mv | (previous_mv << 16);
        width_report[width_results][1] = mv | ((uint32_t)completed_pulses << 16);
        if (++width_results == 3u) return;
    }
    start_mv = mv;
    windows = 10u;
    TIM3_REG(0x2c) = 15u + ticks[width_results];
}
#endif

#ifdef MPPT_SHADOW30
/* Internal compare references only. CCER always zero, pins stay GPIO low.
 * This is not an output-enable driver. Never connect this model to gates. */
static void shadow_timer30(struct plan30 r)
{
    TIM3_REG(0x20) = 0u;
    if (!r.period || !r.bat_end || r.bat_end >= r.pv_end ||
        r.pv_end >= r.refresh_start || r.refresh_start >= r.period) {
        TIM3_REG(0x00) = 0u;
        TIM3_REG(0x24) = 0u;
        return;
    }
    int start = !(TIM3_REG(0x00) & BIT(0));
    if (start) {
        TIM3_REG(0x18) = (7u << 4) | BIT(3) | (6u << 12) | BIT(11);
        TIM3_REG(0x1c) = (6u << 4) | BIT(3);
        TIM3_REG(0x28) = 0u;
        TIM3_REG(0x00) = BIT(7) | BIT(5);
    }
    TIM3_REG(0x00) |= BIT(1); /* UDIS during preload writes */
    TIM3_REG(0x2c) = r.period;
    TIM3_REG(0x34) = r.refresh_start;
    TIM3_REG(0x38) = r.pv_end;
    TIM3_REG(0x3c) = r.bat_end;
    TIM3_REG(0x00) &= ~BIT(1);
    if (start) {
        TIM3_REG(0x14) = BIT(0);
        TIM3_REG(0x00) |= BIT(0);
    }
}
#else
static void boost_timer_init(void)
{
    RCC_APB1ENR |= BIT(1);
    (void)RCC_APB1ENR;
    TIM3_REG(0x00) = BIT(3); /* One pulse, counter stops at zero on overflow. */
    TIM3_REG(0x18) = 7u << 12; /* CH2 PWM2 */
    TIM3_REG(0x1c) = 7u << 4;  /* CH3 PWM2 */
    TIM3_REG(0x38) = 16u;
    TIM3_REG(0x3c) = 16u;
    TIM3_REG(0x2c) = 31u;
    TIM3_REG(0x14) = BIT(0);
#ifdef MPPT_TIMING5
    TIM3_REG(0x10) = 0u; /* Discard the initialization update. */
#endif
#ifdef MPPT_BENCH37
    if (!init37()) return;
#endif
    TIM3_REG(0x20) = BIT(4) | BIT(8);
    gpio_mode(mppt_pv_hin, 10u);
    gpio_mode(mppt_bat_lin, 10u);
}
#endif

#ifdef MPPT_TIMING5
static void collect_timer_update(void)
{
#ifdef MPPT_BENCH37
    unsigned count=COUNT37(0x24);
    completed_pulses+=(uint16_t)(count-previous37);
    previous37=count;
#else
    if (TIM3_REG(0x10) & BIT(0)) {
        TIM3_REG(0x10) = 0u;
        ++completed_pulses;
    }
#endif
}
#endif

#ifdef MPPT_CV19
static int bench_transfer_checked(unsigned pv, unsigned bat)
{
#ifdef MPPT_BENCH37
    if (fault37) return 0;
#endif
    if (TIM3_REG(0x00) & BIT(0)) return 0;
    REG32(0x40010810u) = BIT(6);
    uint16_t start = (uint16_t)REG32(0x40000024u);
    collect_timer_update();
    unsigned ticks = limit_request(pv, bat);
    /* 1 MHz TIM2, include one extra tick for quantization. Never wait
     * indefinitely with LIN high. A late refresh skips this request. */
    unsigned budget = 64u;
    uint16_t elapsed;
    do {
        elapsed = (uint16_t)(REG32(0x40000024u) - start);
    } while (elapsed < 21u && --budget);
    REG32(0x40010810u) = BIT(22);
    if (elapsed < 21u || elapsed > 75u || !ticks) return 0;
#ifdef MPPT_BENCH35
    unsigned raw35 = ADC2_REG(0x4c) & 4095u;
    unsigned delta35 = raw35 > current_zero ? raw35 - current_zero : 0;
    if (delta35 >= CURRENT_LIMIT_COUNTS) {
#ifdef MPPT_BENCH39
        seen39=load.fold=1;
#endif
        return 0;
    }
    struct packet35 p = plan35(pv,bat,ticks,
        !cv_limited && cv_ticks == CV_MAX_TICKS && density == DUTY_ONE,delta35);
#ifdef MPPT_BENCH36
    if (p.lead && ticks == 32 && bat >= 38000u && bat < 52800u &&
        !cv_limited && density == DUTY_ONE)
        p.count = packet_count36(bat);
#endif
    /* Reserve two ticks for the prefix even at full demand. */
    if (ticks + p.lead > 32) ticks = 32 - p.lead;
#ifdef MPPT_BENCH37
#ifdef MPPT_BENCH38
    unsigned hw37 = ticks+p.lead==32 && bat>=GROUP_MIN38 && bat<CV_REF-100u &&
#ifdef MPPT_BENCH39
        !input39(pv) && delta35<CC39 && !cv_limited &&
#else
        pv>=23000 && pv<=23750 && delta35<FOLDBACK38 && !cv_limited &&
#endif
        density==DUTY_ONE && load.state==DRIVE38;
    if (delta35>=FOLDBACK38) { load.fold=1; return 0; }
#else
    unsigned hw37 = p.lead && ticks==BASE37 && bat>=38000u && bat<CV_REF-100u;
#endif
    TIM3_REG(8)=hw37 ? 6u : 0u;
    if (hw37) {
        ticks=overlap37(bat);
#ifdef MPPT_BENCH41
        if (bat<34000u && ticks>38u) ticks=38u;
#endif
#ifdef MPPT_BENCH38
        if (!p.lead) ticks=32;
#endif
        p.count=MAX36;
#ifndef MPPT_BENCH39
        limit_ticks=ticks+p.lead;
        limit_ma=((pv+1000u)*limit_ticks+359u)/360u;
        if (limit_ma>limit_max_ma) limit_max_ma=limit_ma;
#endif
    }
#endif
#ifdef MPPT_BENCH39
    unsigned total39=width39(pv,ticks+p.lead);
    if (total39<=p.lead) return 0;
    ticks=total39-p.lead;
    limit_ticks=total39;
    limit_ma=((pv+1000u)*total39+359u)/360u;
    if (limit_ma>limit_max_ma) limit_max_ma=limit_ma;
#endif
    TIM3_REG(0x38) = 16u;
    TIM3_REG(0x3c) = 16u + p.lead;
    TIM3_REG(0x2c) = 15u + ticks + p.lead;
    unsigned sent = 0;
#ifdef MPPT_BENCH37
    if (hw37) {
#ifdef MPPT_BENCH41
        uint16_t begin41=(uint16_t)REG32(0x40000024u);
        sample_mv41=bat;
        while (sent<MAX36) {
            if (sent && !refresh36(sent)) break;
            if (sample_mv41>=CV_REF-100u || (ADC2_REG(0)&1u)) break;
            unsigned error41=CV_REF-sample_mv41;
            unsigned n=1u+error41/1000u;
            if (n>8) n=8;
            if ((!p.lead || sample_mv41<34000u) && n>4) n=4;
            unsigned elapsed41=(uint16_t)(REG32(0x40000024u)-begin41);
            if (elapsed41>=900u) break;
            unsigned slots=(900u-elapsed41)/17u;
            if (n>slots) n=slots;
            if (n>MAX36-sent) n=MAX36-sent;
            if (!n) break;
            /* Re-read voltage between trains. Reduce width immediately on
             * approach, never increase it beyond the slow loop request. */
            unsigned cap41=BASE37+p.lead+error41/400u;
            if (sample_mv41<34000u && cap41>40u) cap41=40u;
            unsigned out41=total39<cap41 ? total39 : cap41;
            TIM3_REG(0x2c)=15u+out41;
            limit_ticks=out41;
            ticks=out41-p.lead;
            train41=n;
            if (!run37(0)) break;
            sent+=n;
            if (load.fold) break;
        }
        p.count=train41;
#else
        while (sent<p.count) {
            if (sent && !refresh36(sent)) break;
            if (ADC2_REG(0)&1u) break;
            if (!run37(0)) break;
            sent+=4;
#ifdef MPPT_BENCH38
            if (load.fold) break;
#endif
        }
#endif
    } else
#endif
    {
    uint16_t last = 0;
    while (sent < p.count) {
        if (sent) {
            unsigned wait = 64;
            while ((TIM3_REG(0) & BIT(0)) && --wait) {}
            if (!wait || (TIM3_REG(0) & BIT(0)) || !(TIM3_REG(0x10) & 1u)) break;
            collect_timer_update();
#ifdef MPPT_BENCH38
            if ((ADC2_REG(0x4c) & 4095u) >= current_zero + FOLDBACK38) {
                load.fold=1;
                break;
            }
#else
            if ((ADC2_REG(0x4c) & 4095u) >= current_zero + 62u) break;
#endif
            while ((uint16_t)(REG32(0x40000024u) - last) < 17u && --wait) {}
            if (!wait) break;
#ifdef MPPT_BENCH36
            if (!(sent & 3u) && !refresh36(sent)) break;
#endif
        }
        if (ADC2_REG(0) & 1u) break;
        TIM3_REG(0) = BIT(3) | BIT(0);
        last = (uint16_t)REG32(0x40000024u);
        ++sent;
    }
    }
    issued35 += !!sent;
#ifdef MPPT_BENCH36
#ifdef MPPT_BENCH41
    if (hw37 ? !sent : sent<p.count) ++short36;
#else
    if (sent < p.count) ++short36;
#endif
#endif
    report35 = (ticks+p.lead) | (ticks<<8) | (p.count<<16) | (sent<<24);
    return sent;
#else
    TIM3_REG(0x2c) = 15u + ticks;
    if (ADC2_REG(0x00) & BIT(0)) return 0;
    TIM3_REG(0x00) = BIT(3) | BIT(0);
#ifdef MPPT_WIDTH21
    if (ticks == 18u) width_used = ticks;
#endif
    return 1;
#endif
}
#else
static void bench_transfer_pulse(void)
{
    /* Refresh U8 bootstrap with both timer outputs inactive. */
    while (TIM3_REG(0x00) & BIT(0)) {}
#ifdef MPPT_TIMING5
    collect_timer_update();
#endif
    REG32(0x40010810u) = BIT(6);
    __asm volatile (".rept 160\n\tnop\n\t.endr" ::: "memory");
    REG32(0x40010810u) = BIT(22);
    if (!(ADC2_REG(0x00) & BIT(0))) {
        /* 2 us blanking, 2 us diagonal charge, then both off for diode transfer. */
        TIM3_REG(0x00) = BIT(3) | BIT(0);
    }
}
#endif
#else
static void bench_transfer_pulse(void)
{
    /* Nominal 8 MHz HSI. BAT bridge stays off. */
    volatile uint32_t *transfer_bsrr =
        (volatile uint32_t *)(gpio_base(mppt_pv_lin) + 0x10u);
    __asm volatile ("cpsid i" ::: "memory");
    *transfer_bsrr = BIT(mppt_pv_lin.bit);
    __asm volatile (".rept 160\n\tnop\n\t.endr" ::: "memory");
    *transfer_bsrr = BIT(mppt_pv_lin.bit + 16u);
    __asm volatile (".rept 40\n\tnop\n\t.endr" ::: "memory");
    *transfer_bsrr = BIT(mppt_pv_hin.bit);
#if defined(MPPT_BENCH_BATTERY_OUTPUT_5V)
    __asm volatile (".rept 36\n\tnop\n\t.endr" ::: "memory");
#elif defined(MPPT_BENCH_BATTERY_OUTPUT)
    __asm volatile (".rept 24\n\tnop\n\t.endr" ::: "memory");
#else
    __asm volatile (".rept 8\n\tnop\n\t.endr" ::: "memory");
#endif
    *transfer_bsrr = BIT(mppt_pv_hin.bit + 16u);
    __asm volatile ("cpsie i" ::: "memory");
}
#endif

#endif
#ifdef MPPT_BENCH_BATTERY_OUTPUT_10V
#ifdef MPPT_BOOST_52V
#ifdef MPPT_CV16
enum { REGULATION_PAUSE_MV = CV_TARGET_MV };
#else
enum { REGULATION_PAUSE_MV = 52000u };
#endif
#else
#ifdef MPPT_BENCH_BATTERY_OUTPUT_18V
enum { REGULATION_PAUSE_MV = 18000u };
#else
enum { REGULATION_PAUSE_MV = 10000u };
#endif

#ifdef MPPT_BENCH_SCOPE_CAPTURE
enum { SCOPE_CAPTURE_MS = 4000u };
#else
static __attribute__((noinline)) int output_stalled(uint32_t regulation_now,
    uint32_t regulation_start, uint32_t bat_mv, int regulation_pulsing)
{
    static uint32_t watch_start, watch_mv, slots, driven, stalled;
    static int watch_active;
    /* Count available slots, including ADC and CAN scheduling costs. */
    if (!watch_active && regulation_now - regulation_start >= 500u) {
        watch_active = 1;
        watch_start = regulation_now;
        watch_mv = bat_mv;
    }
    if (watch_active) {
        ++slots;
        driven += regulation_pulsing;
        if (regulation_now - watch_start >= 500u) {
            if (driven * 10u >= slots * 9u && bat_mv < REGULATION_PAUSE_MV - 500u &&
                bat_mv < watch_mv + 100u) {
                ++stalled;
            } else {
                stalled = 0;
            }
            watch_start = regulation_now;
            watch_mv = bat_mv;
            slots = driven = 0;
            if (stalled >= 4u) {
                return 1;
            }
        }
    }
    return 0;
}
#endif
#endif
#endif

#ifdef MPPT_SCOPE32
#if !defined(MPPT_SHADOW30) || !defined(MPPT_BENCH_PROTECTION) || defined(MPPT_SCOPE31)
#error Invalid scope configuration
#endif
/* Logic supply only. Physical isolation of driver power is mandatory. */
static unsigned scope_state;
static void scope32(unsigned pv, unsigned bat, unsigned fault, unsigned ready)
{
    static unsigned good;
    if (pv >= 25u || bat >= 25u || fault || scope_state == 2u) {
        TIM3_REG(0x20) = 0;
        TIM3_REG(0) = 0;
        if (scope_state != 2u) disable_half_bridges();
        scope_state = 2u;
        return;
    }
    if (scope_state || ++good < 3000u || !ready) return;
    TIM3_REG(0x28) = 0;
    TIM3_REG(0x2c) = 132;
    TIM3_REG(0x38) = 119;
    TIM3_REG(0x3c) = 56;
    TIM3_REG(0x18) = 6u << 12;
    TIM3_REG(0x1c) = 7u << 4;
    TIM3_REG(0x14) = 1;
    TIM3_REG(0x20) = BIT(4) | BIT(8);
    TIM3_REG(0) = 1;
    gpio_mode(mppt_pv_hin, 10u);
    gpio_mode(mppt_bat_lin, 10u);
    scope_state = 1;
}
#endif
#ifdef MPPT_SCOPE31
#if !defined(MPPT_SHADOW30) || !defined(MPPT_BENCH_PROTECTION)
#error Scope requires isolated shadow build
#endif
#define T1S(off) REG32(0x40012c00u + (off))
static void scope31(void)
{
    /* Debug header only. CH2 PWM1, CH3 PWM2. Common wrap edge
       approximates two separate captures, not measured dead time. */
    RCC_APB2ENR |= BIT(11);
    (void)RCC_APB2ENR;
    T1S(0x2c) = 132;
    T1S(0x38) = 119;
    T1S(0x3c) = 56;
    T1S(0x18) = 6u << 12;
    T1S(0x1c) = 7u << 4;
    T1S(0x14) = 1;
    T1S(0x20) = BIT(4) | BIT(8);
    gpio_mode(mppt_usart1_tx, 10u);
    gpio_mode(mppt_usart1_rx, 10u);
    T1S(0x44) = BIT(15);
    T1S(0) = 1;
}
#endif

int main(void)
{
    /* Reset clocks: HSI 8 MHz, APB2 8 MHz, ADC prescaled to 4 MHz. */
    RCC_APB2ENR |= BIT(2) | BIT(3) | BIT(4);
    (void)RCC_APB2ENR;
    disable_half_bridges();

    RCC_APB2ENR |= BIT(9);
#ifndef MPPT_BENCH_PROTECTION
    RCC_APB2ENR |= BIT(14);
    (void)RCC_APB2ENR;
    gpio_mode(mppt_usart1_tx, 10u); /* Alternate-function push-pull */
    gpio_mode(mppt_usart1_rx, 4u);  /* Floating input */
    USART_BRR = (HSI_HZ + 115200u / 2u) / 115200u;
    USART_CR1 = BIT(13) | BIT(3) | BIT(2); /* UE, TE, RE; reset frame is 8N1 */
#endif
    adc_init();

    RCC_APB2ENR |= BIT(0);
    (void)RCC_APB2ENR;
    AFIO_MAPR = 2u << 24; /* Disable JTAG to release PB4, retain SWD. */
#ifdef MPPT_SCOPE31
    scope31();
#endif
    systick_start(1);
    SYST_CSR = BIT(2) | BIT(1) | BIT(0);
    unsigned can_init_code = can_init();
    int can_ready = can_init_code == 0u;
#ifdef MPPT_BOOST_52V
    can_last_ack_ms = milliseconds;
    can_wait_ms = 3u; /* Bound both waits during recovery with IWDG running. */
    if (can_ready) can_send(0x123u, 4u, 0x44332211u, 0u);
    uint32_t last_can_reset = milliseconds;
#ifndef MPPT_STANDALONE13
    unsigned can_diagnostic = 0u;
#endif
#ifdef MPPT_CAN4
    int can_inhibit = 0;
#ifdef MPPT_RESUME9
#ifndef MPPT_STANDALONE13
    uint32_t inhibited_since = 0;
#endif
    uint8_t resume_count = 0;
#endif
#endif
#endif
#ifndef MPPT_DISPLAY_BATTERY_CURRENT
    const uint8_t init_digits[] = {0x3f, 0, 0, 0, 0, 0x6d, 0x7d, 0x07};
    display_frames[2] = 0x39u | (0x3fu << 8) |
                        ((uint32_t)init_digits[can_init_code] << 16);
#endif
#ifndef MPPT_BENCH_PROTECTION
    uart_puts(can_ready ? "CAN NORMAL 125 kbit/s\r\n" : "CAN INIT FAIL\r\n");
#endif
#if defined(MPPT_BENCH_LOW_VOLTAGE_REGULATION)
#ifdef MPPT_BENCH_CAN_TELEMETRY_ONLY
    const int regulation_enabled = 0;
#else
    const int regulation_enabled = 1;
#endif
    uint32_t regulation_start = milliseconds + 3000u;
#ifdef MPPT_CONTINUOUS24
    int startup_complete = 0;
#endif
#ifndef MPPT_BENCH_BATTERY_OUTPUT_5V
    uint32_t next_regulation_sample = regulation_start;
#endif
    int regulation_pulsing = 0;
    unsigned regulation_fault = 0;
    unsigned regulation_pulses = 0;
#ifdef MPPT_BENCH_PROTECTION
    uint32_t reset_cause = RCC_CSR;
    RCC_CSR |= BIT(24); /* Clear sticky reset flags for the next boot. */
    if (reset_cause & BIT(29)) protection_flags |= BIT(4);
    if (reset_cause & BIT(28)) protection_flags |= BIT(5);
    if (protection_flags & (BIT(4) | BIT(5))) {
        protection_latch(&regulation_fault, FAULT_RESET, 0xffffu, 0u);
    }
    IWDG_KR = 0xccccu;
    IWDG_KR = 0x5555u;
    REG32(0x40003008u) = 255u; /* Reset prescaler /4, nominal 25.6 ms at 40 kHz. */
    while (REG32(0x4000300cu)) {}
    IWDG_KR = 0xaaaau;
    uint32_t watchdog_tick = milliseconds;
    current_monitor_start();
    uint16_t zero_min = 4095u, zero_max = 0u;
    unsigned zero_sum = 0, zero_samples = 0;
#endif
#if defined(MPPT_BENCH_BATTERY_OUTPUT_5V)
    /* TIM2 free-runs at 1 MHz to schedule the bench pulses. */
#ifdef MPPT_BENCH_BATTERY_OUTPUT_10V
#ifdef MPPT_BOOST_52V
    uint16_t regulation_interval_us = 1000u;
#ifdef MPPT_SHADOW30
    RCC_APB1ENR |= BIT(1);
    (void)RCC_APB1ENR;
    shadow_timer30((struct plan30){0});
#else
    if (!regulation_fault) boost_timer_init();
#ifdef MPPT_BENCH37
    if (fault37) regulation_fault=FAULT_RESET;
#endif
#endif
#else
    const uint16_t regulation_interval_us = 70u;
#endif

#else
    const uint16_t regulation_interval_us = 400u;
#endif
    RCC_APB1ENR |= BIT(0);
    (void)RCC_APB1ENR;
    REG32(0x40000028u) = 7u;      /* PSC */
    REG32(0x4000002cu) = 65535u;  /* ARR */
    REG32(0x40000014u) = BIT(0);  /* EGR: load prescaler */
    REG32(0x40000000u) = BIT(0);  /* CR1: start counter */
    uint16_t last_regulation_tick = (uint16_t)REG32(0x40000024u);
#if defined(MPPT_BENCH_BATTERY_OUTPUT_10V)
#ifdef MPPT_STABLE25
    /* The feedback controller pauses pulses without latching a power fault. */
#elif defined(MPPT_CAL23)
#ifdef MPPT_CONTINUOUS24
    const uint32_t regulation_resume_mv = CV_RESUME_MV;
#else
    const uint32_t regulation_resume_mv = CV_CENTER - 50u;
#endif
    const uint32_t regulation_pause_mv = REGULATION_PAUSE_MV;
    const uint32_t regulation_stop_mv = RAW_TRIP;
#else
    const uint32_t regulation_resume_mv = REGULATION_PAUSE_MV - 300u;
    const uint32_t regulation_pause_mv = REGULATION_PAUSE_MV;
    const uint32_t regulation_stop_mv = REGULATION_PAUSE_MV + 1000u;
#endif
#elif defined(MPPT_BENCH_BATTERY_OUTPUT_8V)
    const uint32_t regulation_resume_mv = 7700u;
    const uint32_t regulation_pause_mv = 8000u;
    const uint32_t regulation_stop_mv = 9000u;
#else
    const uint32_t regulation_resume_mv = 4800u;
    const uint32_t regulation_pause_mv = 5000u;
    const uint32_t regulation_stop_mv = 6000u;
#endif
#elif defined(MPPT_BENCH_BATTERY_OUTPUT)
    const uint32_t regulation_interval_ms = 1u;
    const uint32_t regulation_resume_mv = 3300u;
    const uint32_t regulation_pause_mv = 3600u;
    const uint32_t regulation_stop_mv = 4500u;
#elif defined(MPPT_BENCH_ONE_VOLT)
    const uint32_t regulation_interval_ms = 1u;
    const uint32_t regulation_resume_mv = 800u;
    const uint32_t regulation_pause_mv = 1000u;
    const uint32_t regulation_stop_mv = 2000u;
#else
    const uint32_t regulation_interval_ms = 10u;
    const uint32_t regulation_resume_mv = 200u;
    const uint32_t regulation_pause_mv = 260u;
    const uint32_t regulation_stop_mv = 2000u;
#endif
#elif defined(MPPT_BENCH_TRANSFER_BURST)
    uint32_t next_transfer = milliseconds + 3000u;
#ifdef MPPT_BENCH_TRANSFER_BURST_FAST
    const uint32_t transfer_interval_ms = 10u;
    int transfer_fault = 0;
#else
    const uint32_t transfer_interval_ms = 100u;
#endif
    const unsigned transfer_limit = 4000u / transfer_interval_ms;
    unsigned transfers_left = transfer_limit;
#elif defined(MPPT_BENCH_FIRST_TRANSFER)
    uint32_t transfer_wait_start = milliseconds;
    while ((uint32_t)(milliseconds - transfer_wait_start) < 3000u) {
    }
    bench_transfer_pulse();
#endif
#ifdef MPPT_BENCH_LOW_SIDE_PULSE
    /* Repeat sparse PV low-side probe pulses. Other bridge inputs stay low. */
    uint32_t next_probe = milliseconds + 3000u;
    uint32_t probe_count = 0;
    volatile uint32_t *pv_bsrr = (volatile uint32_t *)(gpio_base(mppt_pv_lin) + 0x10u);
#endif
    uint32_t last_sample = milliseconds;
#ifdef MPPT_TIMING5
    uint32_t adc_us = 0, control_us = 0, samples = 0;
#if !defined(MPPT_CAN6) || defined(MPPT_CV17)
    uint32_t last_can_poll = milliseconds;
#endif
#endif
    for (;;) {
        while ((uint32_t)(milliseconds - last_sample) < 500u) {
#ifdef MPPT_BENCH_PROTECTION
            uint32_t tick = milliseconds;
            if (tick != watchdog_tick) {
                watchdog_tick = tick;
                IWDG_KR = 0xaaaau;
#ifdef MPPT_SHADOW30
#ifdef MPPT_SCOPE32
                unsigned pv32 = adc_read(MPPT_V_PV);
                unsigned bat32 = adc_read(MPPT_V_BAT);
                scope32(pv32, bat32, regulation_fault, protection_flags & 1u);
#else
                if (!regulation_fault) {
                    shadow30_tick(&model30);
                    shadow_timer30(model30.plan);
                } else {
                    shadow_timer30((struct plan30){0});
                }
#endif
#endif
            }
#endif
#ifdef MPPT_BENCH_LOW_VOLTAGE_REGULATION
            uint32_t regulation_now = milliseconds;
#ifdef MPPT_BENCH_BATTERY_OUTPUT_5V
            uint16_t regulation_tick = (uint16_t)REG32(0x40000024u);
            int regulation_due =
                (uint16_t)(regulation_tick - last_regulation_tick) >= regulation_interval_us;
#else
            int regulation_due = (int32_t)(regulation_now - next_regulation_sample) >= 0;
#endif
#if defined(MPPT_BENCH_SCOPE_CAPTURE)
            int regulation_window = (uint32_t)(regulation_now - regulation_start) < SCOPE_CAPTURE_MS;
#elif defined(MPPT_BENCH_BATTERY_OUTPUT_CONTINUOUS)
#ifdef MPPT_CONTINUOUS24
            /* Apply the startup delay once, even after the tick counter wraps. */
            if (!startup_complete && (int32_t)(regulation_now - regulation_start) >= 0)
                startup_complete = 1;
            int regulation_window = startup_complete;
#else
            int regulation_window = (int32_t)(regulation_now - regulation_start) >= 0;
#endif
#if defined(MPPT_CAN4) && !defined(MPPT_STANDALONE13)
            /* Do not start unexpectedly on a late connection. Reset to rearm. */
            if (regulation_window && (!can_ack_seen ||
                regulation_now - can_last_ack_ms >= 1500u)) {
#ifdef MPPT_RESUME9
                if (!can_inhibit) inhibited_since = regulation_now;
#ifdef MPPT_TRIAL10
                if (trial_state == TRIAL_ACTIVE) trial_stop(TRIAL_ABORT);
#endif
#endif
                can_inhibit = 1;
                regulation_pulsing = 0;
            }
#ifdef MPPT_RESUME9
            if (resume_requested) {
                resume_requested = 0;
                if (resume_allowed(can_inhibit, regulation_fault, protection_flags,
                                   regulation_now - can_last_ack_ms,
                                   regulation_now - inhibited_since)) {
                    can_inhibit = 0;
                    regulation_start = regulation_now + 3000u;
                    regulation_window = 0;
                    regulation_interval_us = 1000u;
                    ++resume_count;
                }
            }
#endif
            regulation_window = regulation_window && !can_inhibit;
#endif
#else
            int regulation_window = (uint32_t)(regulation_now - regulation_start) < 15000u;
#endif
            if (regulation_enabled && !regulation_fault && regulation_due && regulation_window) {
#ifdef MPPT_BENCH_BATTERY_OUTPUT_5V
#ifdef MPPT_MATCHED11
                last_regulation_tick = advance_slot(last_regulation_tick, regulation_tick,
                                                     regulation_interval_us);
#else
                last_regulation_tick = regulation_tick;
#endif
#else
                next_regulation_sample = regulation_now + regulation_interval_ms;
#endif
#if defined(MPPT_CV18) || defined(MPPT_STABLE25)
                /* Keep the ADC sequence and acquisition times. Overlap the
                 * PV conversion arithmetic with the BAT acquisition. */
                uint32_t pv_raw = adc_read(MPPT_V_PV);
                ADC_SQR3 = MPPT_V_BAT;
                ADC_CR2 |= BIT(22);
                uint32_t pv_mv = (pv_raw * 82500u + 2047u) / 4095u;
                __asm volatile ("" : : "r"(pv_mv) : "memory");
                while (!(ADC_SR & BIT(1))) {}
                uint32_t bat_mv = ((uint16_t)ADC_DR * 82500u + 2047u) / 4095u;
#else
                uint32_t pv_mv = (adc_read(MPPT_V_PV) * 82500u + 2047u) / 4095u;
                uint32_t bat_mv = (adc_read(MPPT_V_BAT) * 82500u + 2047u) / 4095u;
#endif
#ifdef MPPT_TIMING5
                adc_us += (uint16_t)(REG32(0x40000024u) - regulation_tick);
                ++samples;
#ifdef MPPT_RESTORE15
                unsigned mv16 = bat_mv > 65535u ? 65535u : bat_mv;
                if (mv16 < low_mv) low_mv = mv16;
                if (mv16 > high_mv) high_mv = mv16;
#endif
#endif
#ifdef MPPT_BENCH39
                pv39=input39(pv_mv);
                unsigned faults=0;
#else
                unsigned faults = (pv_mv < 20000u ? BIT(0) : 0u) |
                                  (pv_mv > 26000u ? BIT(1) : 0u);
#endif
#ifndef MPPT_STABLE25
                if (bat_mv >= regulation_stop_mv) faults |= BIT(2);
#endif
#ifdef MPPT_BENCH_PROTECTION
                uint32_t adc_status = ADC2_REG(0x00);
                uint16_t raw = (uint16_t)ADC2_REG(0x4c);
                if (adc_status & BIT(0)) {
                    protection_flags |= BIT(3); /* Sticky ADC analog watchdog event. */
#ifdef MPPT_BENCH39
                    ADC2_REG(0x00)=~BIT(0);
#else
                    faults |= FAULT_OVERCURRENT;
#endif
                }
                if (!(adc_status & BIT(1)) || !(protection_flags & BIT(0))) {
                    faults |= FAULT_CURRENT_SAMPLE;
                }
                uint32_t counts = raw > current_zero ? raw - current_zero : 0u;
#ifdef MPPT_BENCH39
                regulate39(regulation_now,counts,adc_status&1u);
                if (counts>=CC39 || (adc_status&1u)) protection_flags |= BIT(1);
                else protection_flags &= ~BIT(1);
#else
                if (counts >= CURRENT_LIMIT_COUNTS) {
                    protection_flags |= BIT(1);
#ifdef MPPT_CV22
                    cv_limited = 1u;
#endif
#ifdef MPPT_WIDTH21
                    if (width_state == WIDTH_RUN) width_state = WIDTH_ABORT;
#endif
                } else if (counts <= CURRENT_RELEASE_COUNTS) {
                    protection_flags &= ~BIT(1);
                }
#endif
#endif
#ifdef MPPT_BENCH42
#ifdef MPPT_BENCH45
#ifdef MPPT_BENCH47
                if (!thermal39) {
                    if (pwm_mode42) leave42();
                    regulation_pulsing=report35=0;
                    u4guard.established=u4guard.low_active=u4guard.falling=0;
                    if (!faults && !trip42) goto sampled42;
                }
#endif
                if (watch45(&u4guard,regulation_now,pv_mv,bat_mv,raw,
                        pwm_mode42 ? loop42.demand>>8 : (report35>>8)&255u,
                        trip42,load.state==PROBE38 || load.state==DRIVE38))
                    faults|=BIT(3);
                /* Block the first suspect sample, not just the third.
                 * Do not let the startup driver re-energize a collapsed rail. */
                if (!faults && u4guard.falling) {
                    if (pwm_mode42) inhibit42();
                    regulation_pulsing=0;
                    report35=0;
                    goto sampled42;
                }
#endif
                if (faults && pwm_mode42) inhibit42();
#endif
                if (faults) {
#ifdef MPPT_BENCH_PROTECTION
                    protection_latch(&regulation_fault, faults, raw, 0u);
#else
                    disable_half_bridges();
                    regulation_fault = faults;
#endif
                } else {
#ifdef MPPT_FEEDBACK29
#ifdef MPPT_BENCH38
#ifdef MPPT_BENCH39
                    int permit38=!pv39 &&
#ifdef MPPT_BENCH47
                        thermal39 && (use43(pv_mv,bat_mv,pwm_mode42) || counts<limit47(thermal39)) &&
#endif
                        allow38(&load,regulation_now,bat_mv,counts);
#ifdef MPPT_BENCH42
#ifdef MPPT_BENCH43
                    unsigned use42=use43(pv_mv,bat_mv,pwm_mode42);
#else
                    unsigned use42=bat_mv>=pv_mv+4000u && bat_mv>=28000u;
#endif
#ifdef MPPT_BENCH43
                    if (!use42 && !pwm_mode42) reset42();
#endif
                    if (use42 || pwm_mode42) {
                        collect_timer_update();
                        regulation_interval_us=75;
                        unsigned trip=trip42;
                        if (trip || !permit38 || (protection_flags&BIT(1)) || !use42 ||
                            bat_mv>=STOP42 || fault37) {
                            if (pwm_mode42) inhibit42();
                            if (trip&1u || bat_mv>=RAW_TRIP) cv_overvoltage=1;
                            if (trip&2u) seen39=load.fold=1;
                            reset42();
#ifdef MPPT_BENCH45
                            /* Never clear a deadline/bootstrap failure that
                             * arrived after the foreground status snapshot. */
                            __asm volatile ("cpsid i" ::: "memory");
                            trip42&=~(trip&3u);
                            __asm volatile ("cpsie i" ::: "memory");
#else
                            trip42=0;
#endif
                            if (!use42) leave42();
                        } else if (!cv_overvoltage || bat_mv<=CV_RESUME_MV) {
                            cv_overvoltage=0;
#ifdef MPPT_BENCH43
                            if (!pwm_mode42 && !loop42.mode) handoff43(report35,bat_mv);
#endif
                            unsigned span=demand42(pv_mv,bat_mv,counts,thermal39);
                            commit42(span);
                            if (live42) {
                                limit_ticks=HIN42;
                                report35=HIN42 | ((span+TAIL42)<<8) | (loop42.mode<<16) | BIT(31);
                                ++issued35;
                            }
                        }
                        regulation_pulsing=live42;
                        density=loop42.demand*256u/MAX_OVER42;
                        if (!live42) report35=0;
                        goto sampled42;
                    }
#endif
                    if (pv39 || load.state==IDLE38 || load.state==SETTLE38)
                        regulation_pulsing=feedback_drive(bat_mv,regulation_now,1);
                    else regulation_pulsing=permit38 && !(protection_flags & BIT(1)) &&
                        feedback_drive(bat_mv,regulation_now,0);
#else
                    int permit38=allow38(&load,regulation_now,bat_mv,counts);
                    regulation_pulsing = feedback_drive(bat_mv, regulation_now,
                                                        !permit38 || (protection_flags & BIT(1)));
#endif
#else
                    regulation_pulsing = feedback_drive(bat_mv, regulation_now,
                                                        protection_flags & BIT(1));
#endif
#elif defined(MPPT_STABLE25)
                    regulation_pulsing = cv_drive(bat_mv, regulation_pulsing);
#else
                    if (bat_mv <= regulation_resume_mv) {
                        regulation_pulsing = 1;
                    } else if (bat_mv >= regulation_pause_mv) {
                        regulation_pulsing = 0;
                    }
#endif
#ifdef MPPT_BOOST_52V
#ifdef MPPT_BOOST_STEP
                    regulation_interval_us = boost_interval_us(bat_mv);
#ifdef MPPT_MATCHED11
                    int in_window = trial_window(pv_mv, bat_mv);
                    if (trial_state == TRIAL_ACTIVE &&
                        (!in_window || (protection_flags & BIT(1)) ||
                         regulation_now - trial_start_ms >= 5100u)) {
                        trial_stop(TRIAL_ABORT);
                    }
#elif defined(MPPT_TRIAL10)
                    if (trial_state == TRIAL_ACTIVE) {
                        if (!trial_window(pv_mv, bat_mv) || (protection_flags & BIT(1)) ||
                            regulation_now - trial_start_ms >= 5100u) {
                            trial_stop(TRIAL_ABORT);
                        } else {
                            TIM3_REG(0x2c) = 32u;
                        }
                    }
#endif
#else
                    regulation_interval_us = bat_mv < 5000u ? 1000u : 100u;
#endif
#elif defined(MPPT_BENCH_BATTERY_OUTPUT_10V) && !defined(MPPT_BENCH_SCOPE_CAPTURE)
                    if (output_stalled(regulation_now, regulation_start, bat_mv, regulation_pulsing)) {
#ifdef MPPT_BENCH_PROTECTION
                        protection_latch(&regulation_fault, BIT(3), raw, 0u);
#else
                        regulation_fault |= BIT(3);
                        disable_half_bridges();
#endif
                        continue;
                    }
#endif
                    if (regulation_pulsing
#ifdef MPPT_ENERGY7
                        && energy_phase != ENERGY_COAST
#endif
#ifdef MPPT_BENCH_PROTECTION
                        && !(protection_flags & BIT(1))
#endif
                    ) {
#ifdef MPPT_BENCH_PROTECTION
                        /* Catch a conversion that finished during the decisions above. */
                        if (ADC2_REG(0x00) & BIT(0)) {
                            protection_flags |= BIT(3);
#ifdef MPPT_BENCH39
                            seen39=load.fold=1;
                            ADC2_REG(0x00)=~BIT(0);
#else
                            protection_latch(&regulation_fault, FAULT_OVERCURRENT,
                                             (uint16_t)ADC2_REG(0x4c), 0u);
#endif
                            continue;
                        }
#endif
#ifdef MPPT_CV19
                        regulation_pulses += bench_transfer_checked(pv_mv, bat_mv);
#ifdef MPPT_BENCH37
                        if (fault37) protection_latch(&regulation_fault,
                            fault37==2 ? FAULT_OVERCURRENT : FAULT_RESET,
                            fault37==2 ? fault_raw37 : raw,0);
#endif
#else
#ifdef MPPT_LIMIT12
                        if (TIM3_REG(0x00) & BIT(0)) continue;
#ifdef MPPT_CV16
                        unsigned ticks = limit_request(pv_mv, bat_mv);
#else
                        unsigned ticks = limit_request(pv_mv);
#endif
                        if (!ticks) continue;
                        TIM3_REG(0x2c) = 15u + ticks;
#endif
                        bench_transfer_pulse();
                        ++regulation_pulses;
#endif
                    }
                }
#ifdef MPPT_TIMING5
#ifdef MPPT_BENCH42
sampled42:
#endif
                control_us += (uint16_t)(REG32(0x40000024u) - regulation_tick);
#endif
            }
#endif
#ifdef MPPT_BENCH_TRANSFER_BURST
            uint32_t transfer_now = milliseconds;
#ifdef MPPT_BENCH_TRANSFER_BURST_FAST
            int transfer_enabled = !transfer_fault;
#else
            int transfer_enabled = transfers_left != 0u;
#endif
            if (transfer_enabled && (int32_t)(transfer_now - next_transfer) >= 0) {
#ifdef MPPT_BENCH_TRANSFER_BURST_FAST
                if (transfers_left == 0u) {
                    transfers_left = transfer_limit;
                }
#endif
                uint32_t pv_mv = (adc_read(MPPT_V_PV) * 82500u + 2047u) / 4095u;
                uint32_t bat_mv = (adc_read(MPPT_V_BAT) * 82500u + 2047u) / 4095u;
                if (pv_mv >= 20000u && pv_mv <= 26000u && bat_mv < 2000u) {
                    bench_transfer_pulse();
                    --transfers_left;
                    next_transfer = transfer_now + transfer_interval_ms;
#ifdef MPPT_BENCH_TRANSFER_BURST_FAST
                    if (transfers_left == 0u) {
                        next_transfer = transfer_now + 6000u;
                    }
#endif
                } else {
#ifdef MPPT_BENCH_TRANSFER_BURST_FAST
                    transfer_fault = 1;
#else
                    transfers_left = 0;
#endif
                }
            }
#endif
#ifdef MPPT_BENCH_LOW_SIDE_PULSE
            uint32_t now = milliseconds;
            if ((int32_t)(now - next_probe) >= 0) {
                next_probe = now + 100u;
                __asm volatile ("cpsid i" ::: "memory");
                *pv_bsrr = BIT(mppt_pv_lin.bit);
                __asm volatile (".rept 16\n\tnop\n\t.endr" ::: "memory");
                *pv_bsrr = BIT(mppt_pv_lin.bit + 16u);
                __asm volatile ("cpsie i" ::: "memory");
                probe_count = (probe_count + 1u) % 1000u;
            }
#endif
#if defined(MPPT_TIMING5) && (!defined(MPPT_CAN6) || defined(MPPT_CV17))
            if (can_ready && (bench_can_pending || last_can_poll != milliseconds)) {
                last_can_poll = milliseconds;
#else
            if (can_ready) {
#endif
                can_poll();
            }
        }
        last_sample += 500u;
#ifdef MPPT_BOOST_52V
        /* Retry failed startup synchronization or a stuck TX mailbox between bursts. */
        int mailbox_stuck = !(CAN_REG(0x008) & BIT(26)) &&
                            milliseconds - can_mailbox_start >= 1500u;
        int bus_off = (CAN_REG(0x018) & BIT(2)) != 0u;
#ifndef MPPT_STANDALONE13
        can_diagnostic = 0u;
        if (milliseconds - can_last_ack_ms >= 2000u) {
            if (!can_ready) can_diagnostic = can_init_code;
            else if (bus_off) can_diagnostic = 8u;
#ifdef MPPT_CAN4
            else if (((CAN_REG(0x018) >> 4) & 7u) == 3u) can_diagnostic = 2u;
#endif
            else if (mailbox_stuck) can_diagnostic = 9u;
            else can_diagnostic = can_tx_error;
        }
#endif
        if ((!can_ready || (mailbox_stuck && !bus_off)) &&
            milliseconds - last_can_reset >= 2000u) {
#ifdef MPPT_CAN6
            echo_pending = 0;
#endif
            REG32(0x40021010u) |= BIT(25); /* RCC_APB1RSTR CAN1RST */
            REG32(0x40021010u) &= ~BIT(25);
            can_init_code = can_init();
            can_ready = can_init_code == 0u;
            last_can_reset = milliseconds;
            if (can_ready) can_send(0x123u, 4u, 0x44332211u, 0u);
        }
#endif
#ifdef MPPT_BENCH_ISOLATED_PA6
        /* Requires R36 removed and U8 LIN held low externally. */
#ifdef MPPT_BENCH_ISOLATED_PA6_WIDE
        volatile uint32_t *pa6_bsrr = (volatile uint32_t *)(gpio_base(mppt_pv_lin) + 0x10u);
        __asm volatile ("cpsid i" ::: "memory");
        *pa6_bsrr = BIT(mppt_pv_lin.bit);
        __asm volatile (".rept 800\n\tnop\n\t.endr" ::: "memory");
        *pa6_bsrr = BIT(mppt_pv_lin.bit + 16u);
        __asm volatile ("cpsie i" ::: "memory");
#else
        uint32_t pa6_high = (last_sample / 2000u) & 1u;
        REG32(gpio_base(mppt_pv_lin) + 0x10u) =
            BIT(mppt_pv_lin.bit + (pa6_high ? 0u : 16u));
#endif
#endif
        uint32_t pv_voltage_count = 0;
#ifdef MPPT_BENCH48
        unsigned bad48=0;
#endif
        uint32_t pv_current_count = 0;
        uint32_t bat_voltage_count = 0;
#ifdef MPPT_BENCH_LOW_VOLTAGE_REGULATION
        uint16_t temp_raw[3] = {0};
#endif
#if defined(MPPT_BENCH_CURRENT_DISPLAY) || defined(MPPT_BENCH_LOW_VOLTAGE_REGULATION)
        uint32_t current_sense_count = 0;
#endif
        for (unsigned i = 0; i < sizeof inputs / sizeof inputs[0]; ++i) {
            enum mppt_adc_channel channel = inputs[i].channel;
            uint16_t raw = adc_read(channel);
            service44();
#ifdef MPPT_BENCH_LOW_VOLTAGE_REGULATION
            if (channel >= MPPT_TEMP1 && channel <= MPPT_TEMP3) {
                temp_raw[channel - MPPT_TEMP1] = raw;
            }
#endif
            if (channel == MPPT_V_PV) {
                pv_voltage_count = raw;
            }
            if (channel == MPPT_V_BAT) {
                bat_voltage_count = raw;
            }
#if defined(MPPT_BENCH_CURRENT_DISPLAY) || defined(MPPT_BENCH_LOW_VOLTAGE_REGULATION)
            if (channel == MPPT_I_CS) {
                current_sense_count = raw;
            }
#endif
            if (channel >= MPPT_I_PV4 && channel <= MPPT_I_PV1) {
#ifdef MPPT_BENCH48
                if (raw>=4090u) bad48=1;
#endif
                pv_current_count += raw;
            }
#ifndef MPPT_BENCH_PROTECTION
            if (i != 0u) {
                uart_putc(' ');
            }
            uart_puts(inputs[i].name);
            uart_putc('=');
            uart_raw_value(raw);
#endif
        }
        /* Nominal 3.3 V reference. PV divider is 25:1; each shunt chain is 1 V/A. */
        uint32_t pv_millivolts = (pv_voltage_count * 82500u + 2047u) / 4095u;
        uint32_t pv_milliamps = (pv_current_count * 3300u + 2047u) / 4095u;
        uint32_t bat_millivolts = (bat_voltage_count * 82500u + 2047u) / 4095u;
#ifdef MPPT_CV16
        /* Independent telemetry only. Keep the fast protection path unchanged. */
        (void)adc_read(MPPT_V_BAT);
        unsigned sum = 0u;
        for (unsigned n = 0; n < 8u; ++n) {
            sum += adc_read(MPPT_V_BAT);
            service44();
        }
        unsigned repeated_mv = (sum * 82500u + 16380u) / 32760u;
        repeat_report = (bat_millivolts & 65535u) | (repeated_mv << 16);
#endif
#ifndef MPPT_BENCH_PROTECTION
        uart_puts(" CHARGE=");
        uart_puts(charge_status(pv_millivolts, bat_millivolts, bat_voltage_count));
        uart_puts("\r\n");
#endif
        display_frames[0] = display_number(pv_millivolts, BIT(24));
        display_frames[1] = display_number(pv_milliamps, BIT(23));
#if defined(MPPT_BENCH_LOW_VOLTAGE_REGULATION)
        uint32_t elapsed = milliseconds - regulation_start;
#if defined(MPPT_BENCH_PROTECTION)
        const uint16_t sensors[] = {temp_raw[0], temp_raw[2], temp_raw[1]};
        unsigned temp_mask = 0u;
#ifdef MPPT_BENCH39
        hottest39=INT16_MIN;
#endif
#ifdef MPPT_CV22
        int cv_cool = 1;
#endif
        for (unsigned i = 0; i < 3; ++i) {
#ifdef MPPT_BENCH39
            int t=ntc_deci_c(sensors[i]);
            service44();
            if (t==INT16_MIN) temp_mask|=BIT(i);
            else if (t>hottest39) hottest39=t;
#else
#ifdef MPPT_CV22
            int t = ntc_deci_c(sensors[i]);
            if (t >= 400) cv_cool = 0;
            if (t == INT16_MIN || t >= 450) temp_mask |= BIT(i);
#endif
            if (sensors[i] <= 1000u || sensors[i] >= 4079u) temp_mask |= BIT(i);
#endif
        }
#ifdef MPPT_BENCH39
        thermal39=temperature39(hottest39);
#endif
        uint32_t current_status = ADC2_REG(0x00);
        current_sense_count = ADC2_REG(0x4c);
        if (temp_mask) {
            protection_latch(&regulation_fault, FAULT_TEMP, current_sense_count, temp_mask);
        }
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
#elif defined(MPPT_BENCH_BATTERY_OUTPUT_10V)
        /* Raw NTC divider guard only, pending temperature calibration. */
        for (unsigned i = 0; i < 3; ++i) {
            if (temp_raw[i] <= 1000u || temp_raw[i] >= 4079u) {
                regulation_fault |= BIT(4);
                disable_half_bridges();
            }
        }
#endif
        service44();
        unsigned phase = 0u; /* Waiting for the startup delay. */
        if (!regulation_enabled) {
            phase = 5u; /* Telemetry only, bridge disabled. */
        } else if (regulation_fault) {
            phase = 4u;
#ifdef MPPT_CAN4
        } else if (can_inhibit) {
            phase = 5u;
#endif
        } else if (
#ifdef MPPT_CONTINUOUS24
                   startup_complete ||
#endif
                   (int32_t)elapsed >= 0) {
#if defined(MPPT_BENCH_SCOPE_CAPTURE)
            phase = elapsed >= SCOPE_CAPTURE_MS ? 3u :
                    ((regulation_pulsing && !(protection_flags & BIT(1))) ? 1u : 2u);
#elif defined(MPPT_BENCH_BATTERY_OUTPUT_CONTINUOUS)
            phase = regulation_pulsing ? 1u : 2u;
#ifdef MPPT_BENCH_PROTECTION
            if (protection_flags & BIT(1)) phase = 2u;
#endif
#else
            phase = elapsed >= 15000u ? 3u : (regulation_pulsing ? 1u : 2u);
#endif
        }
#ifdef MPPT_ENERGY7
        if (RCC_APB1ENR & BIT(1)) collect_timer_update();
        energy_sample(elapsed, bat_millivolts, phase);
        if (energy_phase == ENERGY_COAST) phase = 2u;
#endif
#ifdef MPPT_BENCH38
        if (load.state==IDLE38 && !regulation_fault) phase=5;
#ifdef MPPT_BENCH39
        if (pv39 && !regulation_fault) phase=5;
        diag39[0]=pv39 | ((unsigned)(current39<1000 || load.fold)<<8) |
                  ((unsigned)(uint16_t)hottest39<<16);
        diag39[1]=thermal39 | (current39<<16);
#endif
        diag38[0]=load.state | (load.fold<<8) | (load.quiet<<16);
        diag38[1]=current_zero | (current_sense_count<<16);
#endif
        bench_can_voltage[0] = pv_millivolts;
        bench_can_voltage[1] = bat_millivolts;
        bench_can_status[0] = (regulation_pulses & 0xffffu) |
                              (phase << 16) | (regulation_fault << 24);
        bench_can_status[1] = current_sense_count | ((milliseconds / 1000u & 0xffffu) << 16);
        /* Connector order J5, J6, J7 corresponds to TEMP1, TEMP3, TEMP2. */
#ifndef MPPT_BENCH_PROTECTION
        const uint16_t sensors[] = {temp_raw[0], temp_raw[2], temp_raw[1]};
#endif
        uint32_t near_ground = 0;
        uint32_t near_supply = 0;
        for (unsigned i = 0; i < 3; ++i) {
            if (sensors[i] <= 16u) near_ground |= BIT(i);
            if (sensors[i] >= 4079u) near_supply |= BIT(i);
        }
        bench_can_thermistors[0] = sensors[0] | ((uint32_t)sensors[1] << 16);
        bench_can_thermistors[1] = sensors[2] | (near_ground << 16) | (near_supply << 24);
        bench_can_pending = BIT(0) | BIT(1) | BIT(2);
#ifdef MPPT_BENCH39
        bench_can_pending |= BIT(20);
#endif
#ifdef MPPT_BENCH38
        bench_can_pending |= BIT(19);
#endif
#ifdef MPPT_BENCH_PROTECTION
        unsigned flags = protection_flags | (regulation_fault ? BIT(2) : 0u);
        unsigned detail = regulation_fault ? trip_temp_mask : temp_mask;
        uint16_t reported_raw = regulation_fault ? trip_current_raw : current_sense_count;
        bench_can_protection[0] = 1u | (flags << 8) | (regulation_fault << 16) | (detail << 24);
        bench_can_protection[1] = current_zero | ((uint32_t)reported_raw << 16);
        bench_can_temperature[0] = (uint16_t)ntc_deci_c(sensors[0]) |
                                   ((uint32_t)(uint16_t)ntc_deci_c(sensors[1]) << 16);
        bench_can_temperature[1] = (uint16_t)ntc_deci_c(sensors[2]);
        bench_can_pending |= BIT(3) | BIT(4);
#ifdef MPPT_BOOST_STEP
        static unsigned previous_requests;
        uint16_t requests = (uint16_t)(regulation_pulses - previous_requests);
        previous_requests = regulation_pulses;
        boost_report = regulation_interval_us | ((uint32_t)requests << 16);
        bench_can_pending |= BIT(5);
#ifdef MPPT_TIMING5
        /* The slow ADC scan above outlasts the final one-shot in this window. */
        if (RCC_APB1ENR & BIT(1)) collect_timer_update();
#ifdef MPPT_BENCH42
        diag42[0]=live42 | (loop42.mode<<8) | ((loop42.demand>>8)<<16) | ((timeout42&255u)<<24);
        diag42[1]=output_current_ma(current_sense_count) | (MA39<<16);
#ifdef MPPT_BENCH47
        diag42[1]=(diag42[1]&65535u) | ((2u*thermal39)<<16);
#endif
        bench_can_pending|=BIT(21);
#ifdef MPPT_BENCH45
        bench_can_pending|=BIT(22);
#ifdef MPPT_BENCH46
#ifdef MPPT_BENCH48
        if (!startup_complete && !input39(pv_millivolts)) {
#ifdef MPPT_BENCH49
            open49=pv_millivolts;
#endif
            pv48.floor=pv_millivolts*65u/100u;
            if (pv48.floor<10500u) pv48.floor=10500u;
        }
        track48(pv_millivolts,pv_milliamps,live42 && !regulation_fault &&
                load.state==DRIVE38 && !trip42,loop42.demand>>8,
                bat_millivolts+250u>=CV_REF ||
                (diag42[1]&65535u)+10u>=2u*thermal39,bad48);
#ifdef MPPT_BENCH50
        snap50[0]=(calibrated_mv(bat_millivolts)&65535u) | (pv_millivolts<<16);
        snap50[1]=((milliseconds/1000u)&65535u) | (reset_cause&0xff000000u)
                  | ((live42 ? (loop42.demand>>8) : 0u)<<16);
        bench_can_pending|=BIT(26);
#endif
        bench_can_pending|=BIT(24)|BIT(25);
        service44();
#endif
        bench_can_pending|=BIT(23);
#endif
#endif
        if (pwm_mode42) {
            /* Free-running cycles have no one-shot request count. */
            requests=0xffffu;
            boost_report=regulation_interval_us | ((uint32_t)completed_pulses<<16);
        }
#endif
        service44();
        timing_report[0] = completed_pulses | (samples << 16);
#ifdef MPPT_BENCH33
        pulse33[0] = requests | ((uint32_t)completed_pulses << 16);
        pulse33[1] = (phase << 16) | (regulation_fault << 24);
        if (RCC_APB1ENR & BIT(1)) pulse33[1] |= TIM3_REG(0x20) & 0xffffu;
        bench_can_pending |= BIT(15);
#endif
#ifdef MPPT_RESTORE15
        range_report = samples ? low_mv | (high_mv << 16) : 0u;
#ifdef MPPT_CV16
#ifdef MPPT_BENCH35
        held_samples = samples - issued35;
        slots35 = issued35 | (samples << 16);
#ifdef MPPT_BENCH36
        diag36[0] = checks36 | (short36 << 16);
        diag36[1] = reasons36 | (peak36 << 16);
#ifdef MPPT_BENCH37
        diag37[0] = fault37 | (PERIOD37<<8) | (extra37<<16) | (selftest37<<24);
        diag37[1] = groups37 | (fault_raw37<<16);
        groups37=0;
        bench_can_pending |= BIT(18);
#endif
        checks36 = short36 = reasons36 = peak36 = 0;
        bench_can_pending |= BIT(17);
#endif
        issued35 = 0;
#ifdef MPPT_BENCH42
        if (pwm_mode42 && !live42) report35=0;
#endif
        if (!requests) report35 = 0;
        bench_can_pending |= BIT(16);
#else
        held_samples = samples - requests;
#endif
#ifdef MPPT_FEEDBACK29
        unsigned flags29 = 0u;
        if (regulation_fault || !samples || cv_overvoltage || cv_limited || !cv_cool ||
#ifdef MPPT_BENCH39
            input39(pv_millivolts)) flags29 = 3u;
#else
            pv_millivolts < 23000u || pv_millivolts > 23750u) flags29 = 3u;
#endif
        else if (low_mv >= CV_RESUME_MV - 50u && high_mv <= CV_TARGET_MV + 50u)
            flags29 = 2u;
        else if (high_mv < CV_RESUME_MV && density == DUTY_ONE &&
#ifdef MPPT_BENCH37
                 limit_ticks == TOP37+PREFIX37 &&
#else
                 limit_ticks == CV_MAX_TICKS &&
#endif
#ifdef MPPT_BENCH41
                 !held_samples && ((report35 >> 16)&255u)==8u &&
#elif defined(MPPT_BENCH36)
                 !held_samples && (report35 >> 24) == MAX36 &&
#elif defined(MPPT_BENCH35)
                 !held_samples && (report35 >> 24) == 4u &&
#else
                 requests * 100u >= samples * 99u &&
#endif
                 completed_pulses == requests)
            flags29 = 1u;
        feedback_report[0] = CV_REF | (((density * 1000u + 32768u) >> 16) << 16);
        feedback_report[1] = (repeated_mv & 65535u) | (flags29 << 16);
        bench_can_pending |= BIT(14);
#endif
#ifdef MPPT_STABLE25
        cv_select(!regulation_fault && cv_cool && (protection_flags & 1u) &&
#ifdef MPPT_BENCH39
                  !input39(pv_millivolts));
#else
                  pv_millivolts >= 23000u && pv_millivolts <= 23750u);
#endif
        bench_can_pending |= BIT(12);
#elif defined(MPPT_CV22)
        cv_adjust((phase == 1u || phase == 2u) && cv_cool && samples &&
                  pv_millivolts >= 23000u && pv_millivolts <= 23750u,
                  phase == 1u && completed_pulses && !held_samples &&
                  requests == completed_pulses, repeated_mv, high_mv);
        bench_can_pending |= BIT(12);
#endif
#ifdef MPPT_WIDTH21
        width_window(milliseconds, phase == 1u && completed_pulses && !held_samples &&
                     pv_millivolts >= 23000u && pv_millivolts <= 23750u &&
                     ntc_deci_c(temp_raw[0]) < 400 && ntc_deci_c(temp_raw[1]) < 400 &&
                     ntc_deci_c(temp_raw[2]) < 400, repeated_mv, high_mv);
        bench_can_pending |= BIT(12);
#endif
#ifdef MPPT_CV17
        cv_record(samples && (phase == 1u || phase == 2u), repeated_mv,
                  low_mv, high_mv, held_samples);
        bench_can_pending |= BIT(11);
#ifdef MPPT_CAL23
        cal_report[0] = calibrated_mv(bat_millivolts) |
                        (calibrated_mv(cv_report[1] & 65535u) << 16);
        cal_report[1] = calibrated_mv(cv_report[0] & 65535u) |
                        (calibrated_mv(cv_report[0] >> 16) << 16);
        bench_can_pending |= BIT(13);
#endif
#endif
        bench_can_pending |= BIT(10);
#endif
        low_mv = 65535u;
        high_mv = 0u;
        bench_can_pending |= BIT(9);
#endif
#ifdef MPPT_TRIAL10
#ifdef MPPT_MATCHED11
        matched_sample(phase, bat_millivolts);
        bench_can_pending |= BIT(9);
#endif
        trial_sample(milliseconds, elapsed, phase, pv_millivolts, bat_millivolts);
        bench_can_pending |= BIT(8);
#endif
#ifdef MPPT_WIDTH8
        width_sample(elapsed, bat_millivolts, phase);
        bench_can_pending |= ((1u << width_results) - 1u) << 7;
#endif
        timing_report[1] = samples ? ((adc_us + samples / 2u) / samples) |
                            (((control_us + samples / 2u) / samples) << 16) : 0u;
        service44();
        completed_pulses = 0;
        samples = adc_us = control_us = 0;
        bench_can_pending |= BIT(6);
#ifdef MPPT_RESUME9
        link_report[0] = LINK_VERSION | (phase << 8) | ((uint32_t)can_inhibit << 16) |
                         ((uint32_t)resume_count << 24);
        link_report[1] = milliseconds;
        bench_can_pending |= BIT(7);
#ifdef MPPT_SHADOW30
        model_report[0] = 0x53490000u | ((unsigned)model30.control.guard.blocked << 8) |
                          model30.plan.mode;
        model_report[1] = model30.voltage | (model30.current << 16);
        model_report[2] = model30.plan.reference_ma | (model30.plan.bat_end << 16);
        model_report[3] = model30.seen | (TIM3_REG(0x20) << 16);
#ifdef MPPT_SCOPE32
        model_report[0] = 0x32504353u;
        model_report[1] = (TIM3_REG(0x2c)+1u) | (TIM3_REG(0x38)<<16);
        model_report[2] = TIM3_REG(0x3c) | (TIM3_REG(0x20)<<16);
        model_report[3] = scope_state;
#endif
#ifdef MPPT_SCOPE31
        model_report[0] = 0x31504353u;
        model_report[1] = (T1S(0x2c)+1u) | (T1S(0x38)<<16);
        model_report[2] = T1S(0x3c) | (T1S(0x20)<<16);
        model_report[3] = TIM3_REG(0x20);
#endif
        bench_can_pending |= BIT(8) | BIT(9);
#endif
#ifdef MPPT_LIMIT12
        limit_report[0] = limit_mv | (limit_ticks << 16);
        limit_report[1] = limit_ma | (limit_max_ma << 16);
        bench_can_pending |= BIT(8);
#endif
#endif
#ifdef MPPT_ENERGY7
        if (energy_phase == ENERGY_DONE) bench_can_pending |= BIT(7);
#endif
#endif
#endif
#endif
#ifdef MPPT_DISPLAY_BATTERY_CURRENT
        /* R46 is 50 mOhm and U11 has nominal gain 10, giving 0.5 V/A. */
#ifdef MPPT_BENCH_PROTECTION
        uint32_t output_milliamps = output_current_ma(current_sense_count);
#ifdef MPPT_CAL23
        display_frames[2] = display_number(calibrated_mv(bat_millivolts), BIT(24));
#else
        display_frames[2] = display_number(bat_millivolts, BIT(24));
#endif
#else
        uint32_t output_milliamps = (current_sense_count * 6600u + 2047u) / 4095u;
        display_frames[2] = regulation_fault ? display_number(7090u, 0u) :
                                              display_number(bat_millivolts, BIT(24));
#endif
        display_frames[3] = display_number(output_milliamps, BIT(23));
#if defined(MPPT_BOOST_52V) && !defined(MPPT_STANDALONE13)
#ifdef MPPT_CAN4
        if (!can_diagnostic && can_inhibit) can_diagnostic = 1u;
#endif
        if (can_diagnostic) {
            const uint8_t digits[] = {0, 0x06, 0x5b, 0x4f, 0, 0x6d, 0x7d, 0x07, 0x7f, 0x6f};
            display_frames[3] = 0x39u | (0x3fu << 8) | ((uint32_t)digits[can_diagnostic] << 16);
        }
#endif
#else
        display_frames[3] = regulation_fault ? display_number(7090u, 0u) :
                                              display_number(bat_millivolts, BIT(24));
#endif
#elif defined(MPPT_BENCH_TRANSFER_BURST_FAST)
        uint32_t transfer_display = (transfer_limit - transfers_left) * 10u;
        display_frames[3] = display_number(transfer_fault ? 7090u : transfer_display, 0u);
#elif defined(MPPT_BENCH_TRANSFER_BURST)
        display_frames[3] = display_number(transfers_left ? 7020u : 7030u, 0u);
#elif defined(MPPT_BENCH_FIRST_TRANSFER)
        display_frames[3] = display_number(7010u, 0u);
#elif defined(MPPT_BENCH_ISOLATED_PA6_WIDE)
        display_frames[3] = display_number(6060u, 0u);
#elif defined(MPPT_BENCH_ISOLATED_PA6)
        display_frames[3] = display_number(pa6_high * 3300u, BIT(24));
#elif defined(MPPT_BENCH_LOW_SIDE_PULSE)
        display_frames[3] = display_number(probe_count * 10u, 0u);
#elif defined(MPPT_BENCH_CURRENT_DISPLAY)
        uint32_t current_sense_millivolts = (current_sense_count * 3300u + 2047u) / 4095u;
        display_frames[3] = display_number(current_sense_millivolts, BIT(24));
#else
        display_frames[3] = display_number(bat_millivolts, BIT(24));
#endif
    }
}
