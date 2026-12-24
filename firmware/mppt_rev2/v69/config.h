#pragma once
/* 隔离直流电阻台架。电压、电流、温控和定时器边界沿用共享配置。 */
#include "../control/config.h"
enum {
#ifdef BENCH70
    LINK_VERSION = 70,
#else
    LINK_VERSION = 69,
#endif
    START_DELAY_MS = 3000,
    REPORT_MS = 500,
    CONTROL_US = 75,
    INITIAL_INTERVAL_US = 1000,
    ZERO_SAMPLES = 5
};
