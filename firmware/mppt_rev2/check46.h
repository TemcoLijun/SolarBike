#ifndef CHECK46_H
#define CHECK46_H
enum { VERIFY46=4 };
/* Use only the initial, unpowered decay. No periodic wake pulses in IDLE.
 * With 200 uF, 20 ms loss is ~8% at 1250 ohm, ~18% at 490 ohm.
 * Decline alone can authorize a limited second check, never full drive. */
static int check46(struct load38 *s,unsigned now,unsigned mv,unsigned counts)
{
    if (s->state==PROBE38 && mv>=8000u) {
        s->state=SETTLE38;
        s->since=s->last=now;
    }
    if (s->state==VERIFY46 && (mv>=14000u || mv<4000u || now-s->since>=300u)) {
        s->state=IDLE38;
        s->result=4;
    }
    if (now!=s->last) {
        unsigned age=now-s->since;
        s->last=now;
        if (s->state==SETTLE38 && age>=5u) {
            if (!s->samples) s->start_mv=mv;
            ++s->samples;
            if (counts>=2u && !s->fold) ++s->votes;
            if (age>=25u) {
                s->end_mv=mv;
                unsigned ref=s->start_mv;
                if (age>30u || s->samples<15u || ref<5000u || ref>10000u ||
                    mv<4000u || mv*100u<ref*65u || s->fold) {
                    s->state=IDLE38;
                    s->result=3;
                } else if (mv*100u>ref*97u) {
                    s->state=IDLE38;
                    s->result=2;
                } else if (s->votes>=5u) {
                    s->state=DRIVE38;
                    s->result=1;
                } else {
                    s->state=VERIFY46;
                    s->since=now;
                    s->result=5;
                }
            }
        } else if (s->state==VERIFY46) {
            s->good=(counts>=2u && !s->fold) ? s->good+1u : 0u;
            if (s->good>=5u) { s->state=DRIVE38; s->result=6; }
        } else if (s->state==DRIVE38) {
            s->quiet=counts<2u ? s->quiet+1u : 0u;
            if (s->quiet>=30u) {
                s->state=IDLE38;
                s->result=7;
                s->good=0;
            }
        } else if (s->state==IDLE38 && mv>=4000u &&
                   (s->result==2u || s->result==7u)) {
            /* Passive wake only while a connected load still draws charge. */
            s->good=counts>=2u && !s->fold ? s->good+1u : 0u;
            if (s->good>=5u) {
                s->state=DRIVE38;
                s->good=s->quiet=0;
                s->result=8;
            }
        }
    }
    return !s->fold && (s->state==DRIVE38 || s->state==VERIFY46 ||
                         (s->state==PROBE38 && mv<8000u));
}
#endif
