#define LOAD38_H
/* PA2 is filtered. These are board-specific ADC counts above startup zero,
 * not an instantaneous inductor-current measurement. */
enum { PROBE38, SETTLE38, DRIVE38, IDLE38 };
enum { FOLDBACK38=CC39, RELEASE38=CC39-1, GROUP_MIN38=14000 };
struct load38 {
    unsigned state, since, last, good, quiet, fold;
    unsigned start_mv, end_mv, votes, result, samples;
};
static struct load38 load;
static unsigned diag38[2];
#include "../check46.h"
static int allow38(struct load38 *s,unsigned now,unsigned mv,unsigned counts)
{
    if (counts>=FOLDBACK38) s->fold=1;
    if (counts<=RELEASE38) s->fold=0;
    return check46(s,now,mv,counts);
}
/* Below the grouped region, allow at least 100 us between shots.
 * Avoid unsigned underflow at zero and bound volt-seconds at low BAT. */
static unsigned recovery38(unsigned mv)
{
    return mv>=8000 ? 32 : 16+mv/500;
}
