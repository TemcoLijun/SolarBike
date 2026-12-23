#ifndef SHADOW30_H
#define SHADOW30_H
#include "charger30.h"
struct shadow30 {
    struct controller30 control;
    struct plan30 plan;
    unsigned current, voltage, pv_current, steps, seen;
};
/* Synthetic inputs only. No measurements from the board enter this model. */
void shadow30_tick(struct shadow30 *);
#endif
