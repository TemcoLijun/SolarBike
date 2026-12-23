#pragma once
/* TIM1 partial remap: CH1N on PA7, CH2N on PB0. Main counterparts
 * stay off the GPIO mux. Enable both CCxE/CCxNE to insert DTG=1.
 * Invert the reference modes for N outputs. Both idle states are low. */
#define IDLE64 (BIT(10)|BIT(11)|1u)
static void inhibit64(void)
{
    MASTER37(0x44)=IDLE64;
    MASTER37(0)=0;
}
static void restore64(void)
{
    inhibit64();
    MASTER37(0x20)=0;
    AFIO_MAPR=2u<<24;
    MASTER37(0x44)=0;
    MASTER37(4)=4u<<4;
    MASTER37(0x18)=7u<<4;
    MASTER37(0x34)=12;
    MASTER37(0x30)=3;
    MASTER37(0)=BIT(3);
    COUNT37(8)=(2u<<4)|7;
}
static void prepare64(unsigned w)
{
    inhibit64();
    MASTER37(0x20)=0;
    MASTER37(4)=2u<<4; /* update TRGO to TIM4 ITR0 */
    MASTER37(0x30)=0;
    MASTER37(0x2c)=PERIOD42-1;
    MASTER37(0x18)=(7u<<4)|BIT(3)|(6u<<12)|BIT(11);
    /* First period blank. Both OCREF high from count zero. */
    MASTER37(0x34)=0;
    MASTER37(0x38)=PERIOD42;
    MASTER37(0x14)=1;
    MASTER37(0x10)=0;
    MASTER37(0x34)=HIN42;
    MASTER37(0x38)=lin_ref64(w);
    MASTER37(0x20)=0x55;
    AFIO_MAPR=(2u<<24)|BIT(6);
    COUNT37(8)=7;
    previous37=COUNT37(0x24);
}
