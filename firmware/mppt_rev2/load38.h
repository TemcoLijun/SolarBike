#ifndef LOAD38_H
#define LOAD38_H
/* PA2 is filtered. These are board-specific ADC counts above startup zero,
 * not an instantaneous inductor-current measurement. */
enum { PROBE38, SETTLE38, DRIVE38, IDLE38 };
#ifdef MPPT_BENCH39
enum { FOLDBACK38=CC39, RELEASE38=CC39-1, GROUP_MIN38=14000 };
#else
enum { FOLDBACK38=78, RELEASE38=70, GROUP_MIN38=14000 };
#endif
struct load38 {
    unsigned state, since, last, good, quiet, fold;
#ifdef MPPT_BENCH46
    unsigned start_mv, end_mv, votes, result, samples;
#endif
};
static struct load38 load;
static unsigned diag38[2];
#ifdef MPPT_BENCH46
#include "check46.h"
#endif
static int allow38(struct load38 *s,unsigned now,unsigned mv,unsigned counts)
{
    if (counts>=FOLDBACK38) s->fold=1;
    if (counts<=RELEASE38) s->fold=0;
#ifdef MPPT_BENCH46
    return check46(s,now,mv,counts);
#else
    if (s->state==PROBE38 && mv>=8000) {
        s->state=SETTLE38;
        s->since=s->last=now;
    }
    if (now!=s->last) {
        s->last=now;
        if (s->state==SETTLE38 || s->state==IDLE38) {
            if (now-s->since>=5 || s->state==IDLE38) {
                s->good=counts>=2 ? s->good+1 : 0;
                if (s->good>=5) {
                    s->state=DRIVE38;
                    s->quiet=s->good=0;
                } else if (now-s->since>=25) s->state=IDLE38;
            }
        } else if (s->state==DRIVE38) {
            s->quiet=counts<2 ? s->quiet+1 : 0;
            if (s->quiet>=30) {
                s->since=now;
                s->state=IDLE38;
                s->good=0;
            }
        }
    }
    return !s->fold && (s->state==DRIVE38 || (s->state==PROBE38 && mv<8000));
#endif
}
/* Below the grouped region, allow at least 100 us between shots.
 * Avoid unsigned underflow at zero and bound volt-seconds at low BAT. */
static unsigned recovery38(unsigned mv)
{
    return mv>=8000 ? 32 : 16+mv/500;
}
#endif
