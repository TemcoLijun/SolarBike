/* Exercise the same remap, preload and disarm writes on the host. */
static unsigned tim64[20], count64[20], previous37, map64;
#define MASTER37(x) tim64[(x)/4]
#define COUNT37(x) count64[(x)/4]
#define AFIO_MAPR map64
#define BIT(n) (1u<<(n))
#include "bridge64.h"
static void test_bridge64(void)
{
    for(unsigned w=1;w<=65;w++) {
        prepare64(w);
        assert(AFIO_MAPR==0x2000040 && MASTER37(0x20)==0x55);
        assert(MASTER37(0x18)==0x6878 && MASTER37(0x2c)==132);
        assert(MASTER37(0x34)==119 && MASTER37(0x38)==118-w);
        assert(MASTER37(0x30)==0 && COUNT37(8)==7);
        assert(!(MASTER37(0x44)&BIT(15)));
        MASTER37(0x44)|=BIT(15);
        MASTER37(0)=129;
        inhibit64();
        assert(!MASTER37(0) && MASTER37(0x44)==IDLE64);
        restore64();
        assert(!MASTER37(0x44) && !MASTER37(0x20) && AFIO_MAPR==0x2000000);
        assert(MASTER37(0)==8 && MASTER37(0x34)==12 && COUNT37(8)==39);
    }
    for(unsigned v=10000;v<=30000;v+=250) {
        reset42();
        for(unsigned i=0;i<800;i++) {
            ramp54(i/4);
            unsigned w=demand42(v,54000,60,1000);
            assert(w<=65 && w*(v+1000)<=1368000 && w<=available54(v,54000));
        }
    }
    reset42();
    puts("V64 remap, inhibit, restore and voltage sweep OK");
}
