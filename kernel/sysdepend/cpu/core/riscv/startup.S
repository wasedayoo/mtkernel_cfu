#include <sys/machine.h>
#ifdef CPU_CORE_RISCV

#define _in_asm_source_
#include <config.h>
#include "regset.h"

	.section .text.startup
	.global _start
_start:
	/* Disable interrupts */
	csrw	mstatus, zero
	csrw	mie, zero

	/* Prepare the dedicated interrupt set before enabling any interrupts. */
	SELECT_IRQ_SET
	.option push
	.option norelax
	la	gp, __global_pointer$
	.option pop
	la	sp, Csym(knl_exc_stack) + CNF_EXC_STACK_SIZE

	SELECT_DISPATCH_SET
	/* Set stack pointer */
	la	sp, _stack_top

	/* Set gp (global pointer) */
	.option push
	.option norelax
	la	gp, __global_pointer$
	.option pop

	/* Call Reset_Handler */
	call	Reset_Handler

	/* Loop forever if it returns */
l_loop:
	j	l_loop

#endif /* CPU_CORE_RISCV */
