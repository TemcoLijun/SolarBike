/* One A/B/A comparison per boot, at the 500 ms supervision cadence.
 * Never request extra drive. Invalidate interrupted measurements. */
struct trial59 {
    unsigned phase, stable, a, b, c;
};
static inline unsigned step59(struct trial59 *s,unsigned mv,unsigned ticks,unsigned valid)
{
    if (s->phase==4) return 40;
    if (s->phase==3) {
        if (valid && mv>=s->a+100u) return 39;
        s->phase=4;
        return 40;
    }
    if (!valid || mv<44000 || mv>53000 || ticks!=(s->phase==1 ? 39u:40u)) {
        s->stable=0;
        if (s->phase) s->phase=4;
        return 40;
    }
    if (!s->phase) {
        if (++s->stable<6) return 40;
        s->a=mv;
        s->phase=1;
        return 39;
    }
    if (s->phase==1) {
        s->b=mv;
        s->phase=2;
        return 40;
    }
    s->c=mv;
    s->phase=(s->b>s->a+300u && s->b>s->c+300u) ? 3:4;
    return s->phase==3 ? 39:40;
}
