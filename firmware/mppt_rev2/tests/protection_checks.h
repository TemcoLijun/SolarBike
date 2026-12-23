#pragma once
/* Host tests only. 1 runs a check, 0 skips it. */
#define TEST_OVERVOLTAGE 1
#define TEST_OVERCURRENT 1
#define TEST_DEMAG       1

#if !__STDC_HOSTED__
#error Host tests only
#endif
_Static_assert((TEST_OVERVOLTAGE == 0 || TEST_OVERVOLTAGE == 1) &&
               (TEST_OVERCURRENT == 0 || TEST_OVERCURRENT == 1) &&
               (TEST_DEMAG == 0 || TEST_DEMAG == 1), "Use 0 or 1");
