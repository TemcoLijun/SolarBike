#include <assert.h>
#include <stdio.h>
#include "controller.h"
#include "protection.h"
#include "hold67.h"
#include "protection_checks.h"

int main(void)
{
    if (TEST_OVERVOLTAGE) {
        assert(!hold67(0,HOLD67-1) && hold67(0,HOLD67));
        assert(hold67(1,RELEASE67+1) && !hold67(1,RELEASE67));
        assert(!demand42(21899,55725,33,1000));
        puts("Overvoltage hold and cutoff OK");
    }
    if (TEST_OVERCURRENT) {
        assert(demand42(24000,54000,CC39-1,1000)>0);
        assert(!demand42(24000,54000,CC39,1000));
        assert(!demand42(24000,54000,CC39+1,1000));
        puts("Overcurrent threshold OK");
    }
    if (TEST_DEMAG) {
        assert(!available54(24000,24000));
        /* Snapshot records prior command 21; fresh integer budget is 20. */
        assert(available54(23168,29978)==20);
        assert(demand42(23168,29978,34,1000)==20);
        puts("Demagnetization margin and V67 replay OK");
    }
}

