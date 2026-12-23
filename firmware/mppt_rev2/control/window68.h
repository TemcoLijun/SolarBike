#pragma once
/* Successful nonzero updates, not a cycle-weighted duty measurement. */
struct window68 { unsigned n, sum, lo, hi, starts; };
static inline void record68(struct window68 *s,unsigned w,unsigned starting)
{
    if (s->n==65535u) return;
    if (!s->n || w<s->lo) s->lo=w;
    if (w>s->hi) s->hi=w;
    ++s->n;
    s->sum+=w;
    s->starts+=starting;
}
static inline void snapshot68(struct window68 *s,unsigned out[2])
{
    unsigned mean=s->n ? (100u*s->sum+s->n/2u)/s->n : 0;
    out[0]=s->lo|(s->hi<<8)|(mean<<16);
    out[1]=s->n|(s->starts<<16);
    *s=(struct window68){0};
}
