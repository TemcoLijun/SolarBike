#include <stdint.h>
#ifdef MPPT_SHADOW30
#include <stddef.h>
/* Freestanding ARM EABI helper emitted for zero-initialized control plans. */
void __aeabi_memclr4(void *dst, size_t bytes)
{
    volatile unsigned char *p = dst;
    while (bytes--) *p++ = 0;
}
#endif

extern uint32_t _stack_top, _sidata, _sdata, _edata, _sbss, _ebss;
int main(void);
void systick_handler(void);

#ifdef MPPT_BENCH_PROTECTION
void mppt_safe_outputs(void);
#endif

static void default_handler(void)
{
#ifdef MPPT_BENCH_PROTECTION
    __asm volatile ("cpsid i" ::: "memory");
    mppt_safe_outputs();
    __asm volatile ("dsb" ::: "memory");
    *(volatile uint32_t *)0xe000ed0cu = 0x05fa0004u; /* SYSRESETREQ */
    __asm volatile ("dsb" ::: "memory");
#endif
    for (;;) {
        __asm volatile ("wfi");
    }
}

void reset_handler(void)
{
#ifdef MPPT_BENCH_PROTECTION
    mppt_safe_outputs();
#endif
    const uint32_t *source = &_sidata;
    for (uint32_t *dest = &_sdata; dest < &_edata; ++dest) {
        *dest = *source++;
    }
    for (uint32_t *dest = &_sbss; dest < &_ebss; ++dest) {
        *dest = 0;
    }
    main();
    default_handler();
}

#ifdef MPPT_BENCH42
void timer_deadline42(void);
void adc_trip42(void);
#endif
/* High-density STM32F103 vector table. */
__attribute__((section(".isr_vector"), used))
const uintptr_t vectors[76] = {
    [0] = (uintptr_t)&_stack_top,
    [1] = (uintptr_t)reset_handler,
    [2 ... 14] = (uintptr_t)default_handler,
    [15] = (uintptr_t)systick_handler,
#ifdef MPPT_BENCH42
    [16 ... 33] = (uintptr_t)default_handler,
    [34] = (uintptr_t)adc_trip42,
    [35 ... 43] = (uintptr_t)default_handler,
    [44] = (uintptr_t)timer_deadline42,
    [45 ... 75] = (uintptr_t)default_handler,
#else
    [16 ... 75] = (uintptr_t)default_handler,
#endif
};
