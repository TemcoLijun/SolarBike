/* V63 scope replay only. TIM1 main pins PA8/PA9, no half-bridge mux.
 * CH1N/CH2N enable dead-time internally, their pins stay GPIO inputs. */
#include <stdint.h>
#define R(a) (*(volatile uint32_t *)(a))
#define T(o) R(0x40012c00u+(o))
enum { PERIOD63=133, HEND63=119, LREF63=53, GAP63=1 };
_Static_assert(HEND63-GAP63==118 && PERIOD63-LREF63-GAP63==79 &&
               HEND63-LREF63-GAP63==65, "reference edge mismatch");
void mppt_safe_outputs(void)
{
    R(0x40021018u)|=(1u<<2)|(1u<<3)|(1u<<11);
    (void)R(0x40021018u);
    T(0x44)=0;
    R(0x40010814u)=0xc0;
    R(0x40010c14u)=3;
    R(0x40010800u)=(R(0x40010800u)&0x00ffffffu)|0x22000000u;
    R(0x40010c00u)=(R(0x40010c00u)&0xffffff00u)|0x22;
}
void systick_handler(void) {}
int main(void)
{
    mppt_safe_outputs();
    T(0)=0;
    T(0x28)=0;
    T(0x2c)=PERIOD63-1;
    T(0x34)=HEND63;
    T(0x38)=LREF63;
    T(0x18)=(6u<<4)|(7u<<12);
    T(0x20)=0x55;
    T(0x44)=GAP63;
    T(0x14)=1;
    T(0x10)=0;
    R(0x40010804u)=(R(0x40010804u)&0xffffff00u)|0xaa;
    T(0x44)=(1u<<15)|GAP63;
    T(0)=1;
    for (;;) __asm volatile("wfi");
}
