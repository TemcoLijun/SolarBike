#ifndef DUTY37_H
#define DUTY37_H
/* Regulate pulse width independently of the pulse density integrator.
 * Four quarter-ticks per 125 ns timer count. The 32-tick startup command
 * includes a two-tick U8 prefix, leaving 30 ticks of overlap. */
#ifdef MPPT_BENCH41
enum { BASE37=30, TOP37=46, PERIOD37=133, PREFIX37=2 };
#else
enum { BASE37=30, TOP37=38, PERIOD37=133, PREFIX37=2 };
#endif
static unsigned extra37;
#ifdef MPPT_BENCH38
enum { WIDTH_MIN37=28000 };
#else
enum { WIDTH_MIN37=38000 };
#endif
static void duty_update37(unsigned mv, unsigned limited)
{
    if (limited || mv<WIDTH_MIN37 || mv>=CV_TARGET_MV) extra37=0;
    else if (mv < CV_REF-150 && extra37 < 4*(TOP37-BASE37)) ++extra37;
    else if (mv >= CV_REF-100 && extra37) extra37=extra37>4 ? extra37-4 : 0;
}
static unsigned overlap37(unsigned mv)
{
    if (mv<WIDTH_MIN37 || mv>=CV_TARGET_MV) return BASE37;
    return BASE37+extra37/4;
}
#ifdef MPPT_BENCH41
/* Always leave a full off interval longer than the driven interval. */
_Static_assert(2*(TOP37+PREFIX37)+16 < PERIOD37, "insufficient off time");
#else
_Static_assert((TOP37+PREFIX37)*24750u <= 2750u*360u, "45 uH modeled rise");
#endif
_Static_assert(16+PREFIX37+TOP37 < PERIOD37, "timer pulse exceeds period");
#endif
