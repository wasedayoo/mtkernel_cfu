#ifndef _SYSDEPEND_CPU_CORE_SYSTIMER_
#define _SYSDEPEND_CPU_CORE_SYSTIMER_

#define CLINT_MTIME_L		(*((volatile _UW*)0x6000bff8))
#define CLINT_MTIME_H		(*((volatile _UW*)0x6000bffc))
#define CLINT_MTIMECMP_L	(*((volatile _UW*)0x60004000))
#define CLINT_MTIMECMP_H	(*((volatile _UW*)0x60004004))

#if __riscv_xlen == 64
#include <stdint.h>
#define CLINT_MTIME		(*(volatile uint64_t *)0x6000bff8)
#define CLINT_MTIMECMP		(*(volatile uint64_t *)0x60004000)
#endif

/*
 * Timer tick count.  Simulation defaults to the historical 1 MHz model;
 * an FPGA build supplies the actual CPU/machine-timer clock frequency.
 */
#ifndef CFU_MTKERNEL_TIMER_HZ
#define CFU_MTKERNEL_TIMER_HZ	1000000UL
#endif
#define TIMER_TICK_DIV		(CFU_MTKERNEL_TIMER_HZ / (1000 / TIMER_PERIOD))

/*
 * Timer start processing
 */
Inline void knl_start_hw_timer( void )
{
	UINT	imask;

	DI(imask);

	/* Set first compare value */
#if __riscv_xlen == 64
	CLINT_MTIMECMP = CLINT_MTIME + TIMER_TICK_DIV;
#else
	UW high, low;
	do {
		high = CLINT_MTIME_H;
		low = CLINT_MTIME_L;
	} while (high != CLINT_MTIME_H);

	UW next_low = low + TIMER_TICK_DIV;
	UW next_high = high + (next_low < low ? 1 : 0);

	CLINT_MTIMECMP_L = 0xFFFFFFFF; /* prevent spurious interrupt */
	CLINT_MTIMECMP_H = next_high;
	CLINT_MTIMECMP_L = next_low;
#endif

	/* Enable Machine Timer Interrupt (MTIE = bit 7 in mie) */
	asm volatile("csrs mie, %0" :: "r"(1 << 7));

	EI(imask);
}

/*
 * Clear timer interrupt
 */
Inline void knl_clear_hw_timer_interrupt( void )
{
#if __riscv_xlen == 64
	CLINT_MTIMECMP = CLINT_MTIME + TIMER_TICK_DIV;
#else
	UW high, low;
	do {
		high = CLINT_MTIME_H;
		low = CLINT_MTIME_L;
	} while (high != CLINT_MTIME_H);

	UW next_low = low + TIMER_TICK_DIV;
	UW next_high = high + (next_low < low ? 1 : 0);

	CLINT_MTIMECMP_L = 0xFFFFFFFF;
	CLINT_MTIMECMP_H = next_high;
	CLINT_MTIMECMP_L = next_low;
#endif
}

Inline void knl_end_of_hw_timer_interrupt( void )
{
	/* No processing */
}

/*
 * Timer stop processing
 */
Inline void knl_terminate_hw_timer( void )
{
	/* Disable Machine Timer Interrupt (MTIE = bit 7 in mie) */
	asm volatile("csrc mie, %0" :: "r"(1 << 7));
}

/*
 * Get processing time from the previous timer interrupt to current (nanosecond)
 */
Inline UW knl_get_hw_timer_nsec( void )
{
	return 0;
}

#endif /* _SYSDEPEND_CPU_CORE_SYSTIMER_ */
