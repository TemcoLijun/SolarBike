#pragma once
#include "hold67.h"

/* 仅用于直流电阻台架。按原始反馈电压收窄重叠请求，每 24 mV 一拍。
 * 无积分状态，电压下降时同一次更新即可释放余量。高压停驱仍由 hold67 管理。 */
enum { TAPER70=11, TAPER_START_MV=54000, TAPER_START_TICKS=MAX_OVER42,
       TAPER_MIN_TICKS=36, TAPER_STEP_MV=24 };
static inline unsigned taper70(unsigned bat)
{
    if (bat<=TAPER_START_MV) return MAX_OVER42;
    unsigned reduction=(bat-TAPER_START_MV)/TAPER_STEP_MV;
    if (reduction>=TAPER_START_TICKS-TAPER_MIN_TICKS) return TAPER_MIN_TICKS;
    return TAPER_START_TICKS-reduction;
}
