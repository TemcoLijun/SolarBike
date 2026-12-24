#include <assert.h>
#include <stdio.h>
#include "controller.h"
#include "protection.h"
#include "load.h"
#include "supervisor60.h"
#include "transition56.h"
#ifdef BENCH67
#include "hold67.h"
#ifdef BENCH68
#include "window68.h"
static void replay68(void)
{
    struct window68 s={0};
    unsigned out[2];
    record68(&s,55,1);
    record68(&s,53,0);
    snapshot68(&s,out);
    assert(out[0]==(53u|(55u<<8)|(5400u<<16)) && out[1]==65538);
    snapshot68(&s,out);
    assert(!out[0] && !out[1]);
    assert(demand42(22705,53328,60,1000)==54 && loop42.reason==TIMING);
    assert(demand42(30000,54000,60,1000)==41 && loop42.reason==TIMING);
#ifdef BENCH70
    assert(available54(26000,54900)==49);
    assert(demand42(26000,54900,60,1000)==36 && pv48.ceiling==49);
    assert(!demand42(26000,54900,60,hold67(0,54900) ? 0 : 1000));
#else
    assert(demand42(26000,54900,60,1000)==49 && loop42.reason==TIMING);
#endif
    for(unsigned pv=10000;pv<=30000;pv+=25)
        for(unsigned bat=pv+1;bat<RAW_TRIP;bat+=37){
            unsigned w=available54(pv,bat);
            unsigned old=118*(bat-pv)/bat*4/5;
            assert(w>=old && w<=old+1 && w*5*bat<=472*(bat-pv));
            assert((w+1)*5*bat>472*(bat-pv));
        }
    puts("V68 timing margin and window OK");
}
#endif
static void replay67(void)
{
    struct guard45 g={0};
    assert(!watch45(&g,53,21899,55725,33,56,1,1));
    assert(!use43(21899,55725,1));
    assert(retain67(1,21899,55725,1,1));
    assert(!demand42(21899,55725,33,1000));
    assert(!retain67(1,21899,55725,0,1));
    assert(!retain67(0,21899,55725,1,1));
    assert(!retain67(1,21899,55725,1,2));
    assert(!retain67(1,21899,55725,1,4));
    assert(!retain67(1,9999,55725,1,0));
    assert(hold67(0,HOLD67) && hold67(1,RELEASE67+1));
    assert(!hold67(1,RELEASE67) && use43(23612,RELEASE67,1));
    assert(demand42(23612,RELEASE67,67,1000)>0);
    assert(!watch45(&g,55,23612,RELEASE67,67,0,0,1));
    for(unsigned i=0;i<3;i++)
        assert(watch45(&g,60+i,23612,29918,33,0,0,1)==(i==2?COLLAPSE45:0));
    g=(struct guard45){0};
    for(unsigned i=0;i<3;i++){
        assert(watch45(&g,100+10*i,21899,55725,33,56,1,1)==(i==2?REPEAT_OV45:0));
        if(i<2) assert(!watch45(&g,105+10*i,23612,RELEASE67,67,0,0,1));
    }
    puts("V67 high cutoff, hold, resume and both fault latches OK");
}
#endif
int main(void)
{
#ifdef BENCH67
    replay67();
#ifdef BENCH68
    replay68();
#endif
#endif
#ifdef BENCH70
    for (unsigned pv=10000;pv<=30000;pv+=100) {
        unsigned previous=MAX_OVER42;
        for (unsigned bat=54000;bat<HOLD67;bat++) {
            unsigned cap=available54(pv,bat);
            unsigned budget=1368000u/(pv+1000u);
            if (cap>budget) cap=budget;
            if (cap>MAX_OVER42) cap=MAX_OVER42;
            unsigned w=demand42(pv,bat,60,1000);
            assert(w && w<=cap && pv48.ceiling==cap && loop42.demand==w*256);
            assert((loop42.reason==11)==(w<cap));
            if (bat>54000) assert(w+1>=previous && w<=previous+1);
            previous=w;
        }
    }
    assert(demand42(23000,54512,60,1000)==44);
    assert(demand42(23000,53000,60,1000)==available54(23000,53000));
    assert(!demand42(23000,54512,CC39,1000));
    assert(!demand42(23000,54512,60,0));
    puts("V70 taper, release and limits OK");
#endif
    struct supervisor57 s={0};
    struct load38 l={.state=DRIVE38};
    for(unsigned i=0;i<1000;i++) {
        unsigned n=30+i%80;
        assert(allow38(&l,i,54000,n));
        assert(demand42(16000,54000,n,1000)==65 && lin_ref64(65)==53);
        assert(demand42(24000,54000,n,1000)==52);
    }
    for(unsigned i=1000;i<1030;i++) allow38(&l,i,54000,0);
    assert(l.state==IDLE38 && !demand42(24000,54000,0,0));
    assert(!supervise60(&s,0,750,54000,1,0,0));
    assert(!supervise60(&s,1000,601,0,0,1,0));
    assert(!supervise60(&s,1500,600,0,0,1,0));
    assert(!supervise60(&s,6499,599,0,0,1,0));
    assert(supervise60(&s,6500,600,0,0,1,0)==1000);
    for(unsigned v=10000;v<=30000;v+=250)
        for(unsigned b=24000;b<56000;b+=50) {
            unsigned w=demand42(v,b,60,1000);
            assert(w<=65 && w<=available54(v,b) && w*(v+1000)<=1368000);
            if(b>=CV_TARGET_MV) assert(!w);
            assert(!demand42(v,b,CC39,1000));
            assert(!demand42(v,b,60,0));
        }
    assert(!demand42(30001,54000,60,1000));
    assert(!demand42(9999,54000,60,1000));
    puts("V66 fixed request, load disconnect, thermal restart and limits OK");
}
