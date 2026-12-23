#pragma once
static inline int clamp(int x,int hi) { return x<0 ? 0 : x>hi ? hi : x; }
/* Conditional integration with back calculation when a bound contracts. */
static inline int pi_step(int *acc,int increment,int proportional,int bound)
{
    int x=clamp(*acc,bound);
    if (!((x+proportional>=bound && increment>0) ||
          (x+proportional<=0 && increment<0)))
        x=clamp(x+increment,bound);
    *acc=x;
    return clamp(x+proportional,bound);
}
