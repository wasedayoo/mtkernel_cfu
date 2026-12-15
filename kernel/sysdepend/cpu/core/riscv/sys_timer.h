#ifndef _SYSDEPEND_CPU_CORE_SYSTIMER_
#define _SYSDEPEND_CPU_CORE_SYSTIMER_

#include <stdint.h>

#define CLINT_MTIME_L		(*((volatile _UW*)0x6000bff8))
#define CLINT_MTIME_H		(*((volatile _UW*)0x6000bffc))
#define CLINT_MTIMECMP_L	(*((volatile _UW*)0x60004000))
#define CLINT_MTIMECMP_H	(*((volatile _UW*)0x60004004))

#if __riscv_xlen == 64
#define CLINT_MTIME		(*(volatile uint64_t *)0x6000bff8)
#define CLINT_MTIMECMP		(*(volatile uint64_t *)0x60004000)
#endif


#ifndef CFU_MTKERNEL_TIMER_HZ
#define CFU_MTKERNEL_TIMER_HZ	1000000UL
#endif
#define TIMER_TICK_DIV		(CFU_MTKERNEL_TIMER_HZ / (1000 / TIMER_PERIOD))

Inline uint64_t knl_read_mtime( void )
{
#if __riscv_xlen == 64
	return CLINT_MTIME;
#else
	UW high, low;
	do {
		high = CLINT_MTIME_H;
		low = CLINT_MTIME_L;
	} while (high != CLINT_MTIME_H);
	return ((uint64_t)high << 32) | (uint64_t)low;
#endif
}

Inline uint64_t knl_read_mtimecmp( void )
{
#if __riscv_xlen == 64
	return CLINT_MTIMECMP;
#else
	UW high = CLINT_MTIMECMP_H;
	UW low = CLINT_MTIMECMP_L;
	return ((uint64_t)high << 32) | (uint64_t)low;
#endif
}

Inline void knl_write_mtimecmp( uint64_t val )
{
#if __riscv_xlen == 64
	CLINT_MTIMECMP = val;
#else
	CLINT_MTIMECMP_H = 0xFFFFFFFFU; /* prevent spurious interrupt */
	CLINT_MTIMECMP_L = (UW)val;
	CLINT_MTIMECMP_H = (UW)(val >> 32);
#endif
}

/*
 * Timer start processing
 */
Inline void knl_start_hw_timer( void )
{
	UINT	imask;

	DI(imask);

	/* Set first compare value */
	knl_write_mtimecmp(knl_read_mtime() + (uint64_t)TIMER_TICK_DIV);

	/* Enable Machine Timer Interrupt (MTIE = bit 7 in mie) */
	asm volatile("csrs mie, %0" :: "r"(1 << 7));

	EI(imask);
}

/*
 * Clear timer interrupt
 */
Inline void knl_clear_hw_timer_interrupt( void )
{
	uint64_t now = knl_read_mtime();
	uint64_t next = knl_read_mtimecmp() + (uint64_t)TIMER_TICK_DIV;

	if (next <= now) {
		next = now + (uint64_t)TIMER_TICK_DIV;
	}
	knl_write_mtimecmp(next);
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
