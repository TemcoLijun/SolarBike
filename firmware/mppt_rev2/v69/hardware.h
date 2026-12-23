#pragma once
/* 汇集共享的板级寄存器、驱动和中断状态。仅供本固件的单一编译单元使用。 */
#include "runtime.h"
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
#include "../control/protection.h"
#include "../control/controller.h"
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
#include "../control/load.h"
#include "../control/transition56.h"
static struct transition56 start56;
static unsigned stats56[2];
#include "../control/supervisor57.h"
static struct supervisor57 supervisor;
static unsigned policy_pending, policy_can[4];
#include "../control/supervisor60.h"
#include "../control/hold67.h"
#include "../control/window68.h"

static struct window68 window;
static unsigned report68[2];
static unsigned exit65[2],entry_ms65;
static unsigned handoff55[2], entries55, exits55, first55, last_exit55;


static unsigned cv_overvoltage;
enum { DUTY_ONE = 65536u };
#include "../control/startup.inc"
#include "../drivers/can.inc"
static unsigned snap50[2], status52[2], power52[2], raw52[4];
static unsigned bench_can_pending;
static uint32_t boost_report;
static uint32_t timing_report[2];
static uint32_t pulse33[2];
static uint16_t completed_pulses;
#include "../control/packet35.h"
static unsigned report35, slots35, issued35;
static unsigned diag42[2];
static unsigned diag36[2], checks36, short36, reasons36, peak36;
static unsigned diag37[2];

static uint32_t bench_can_voltage[2];
static uint32_t bench_can_status[2];
static uint32_t bench_can_thermistors[2];

#include "../drivers/telemetry.inc"
