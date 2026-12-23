#ifndef SOLARBIKE_MPPT_REV2_BOARD_H
#define SOLARBIKE_MPPT_REV2_BOARD_H

/* U16, STM32F103RCT6, LQFP64. Channel values are ADC1 hardware numbers. */
#define MPPT_HSE_HZ 8000000UL
enum mppt_adc_channel {
    MPPT_V_PV = 0,     /* PA0 */
    MPPT_V_BAT = 1,    /* PA1 */
    MPPT_I_CS = 2,     /* PA2 */
    MPPT_TEMP1 = 3,    /* PA3 */
    MPPT_TEMP2 = 4,    /* PA4 */
    MPPT_TEMP3 = 5,    /* PA5 */
    MPPT_I_PV4 = 10,   /* PC0 */
    MPPT_I_PV3 = 11,   /* PC1 */
    MPPT_I_PV2 = 12,   /* PC2 */
    MPPT_I_PV1 = 13    /* PC3 */
};

/* Port letter and bit index; independent of the selected STM32 driver. */
typedef struct {
    char port;
    unsigned char bit;
} mppt_pin;

static const mppt_pin mppt_pv_lin  = {'A', 6};
static const mppt_pin mppt_pv_hin  = {'A', 7};
static const mppt_pin mppt_bat_lin = {'B', 0};
static const mppt_pin mppt_bat_hin = {'B', 1};
static const mppt_pin mppt_can_rx = {'A', 11};
static const mppt_pin mppt_can_tx = {'A', 12};
static const mppt_pin mppt_usart1_tx = {'A', 9};
static const mppt_pin mppt_usart1_rx = {'A', 10};
static const mppt_pin mppt_switch_s1 = {'C', 13};
/* J9 contacts 1 through 6, in connector order. */
static const mppt_pin mppt_j9[6] = {
    {'B', 9}, {'B', 8}, {'B', 7}, {'B', 6}, {'B', 5}, {'B', 4}
};

#endif
