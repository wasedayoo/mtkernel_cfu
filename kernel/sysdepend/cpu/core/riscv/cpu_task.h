#ifndef _SYSDEPEND_CPU_CORE_CPUTASK_
#define _SYSDEPEND_CPU_CORE_CPUTASK_

#include <string.h>
#include <stddef.h>
#include <stdint.h>
#include "offset.h"

/*
 * System stack configuration at task startup
 */
typedef struct __attribute__((aligned(16))) {
	uintptr_t	pc;		/* Program counter (mepc) */
	uintptr_t	mstatus;	/* Machine status register (mstatus) */
	uintptr_t	r[31];		/* General registers x1 - x31 */
} SStackFrame;

_Static_assert(sizeof(SStackFrame) == FRAME_SIZE, "dispatch frame size");
_Static_assert(offsetof(SStackFrame, r) == FRAME_REG(1), "dispatch register offset");
_Static_assert(offsetof(TCB, tskctxb.ssp) == TCB_tskctxb, "dispatch TCB offset");

/*
 * Size of system stack area required to write by 'knl_setup_context().'
 */
#define DORMANT_STACK_SIZE	sizeof(SStackFrame)

/*
 * Create stack frame for task startup
 *	Call from 'make_dormant()'
 */
Inline void knl_setup_context( TCB *tcb )
{
	SStackFrame	*ssp;

	ssp = (SStackFrame*)((uintptr_t)tcb->isstack & ~(uintptr_t)15);
	ssp--;

	/* Clear CPU context */
	memset(ssp, 0, sizeof(SStackFrame));

	/* CPU context initialization */
	ssp->pc		= (uintptr_t)tcb->task;			/* Task startup address */
	ssp->mstatus	= 0x1880;				/* MPP = 3 (Machine Mode), MPIE = 1 */
	ssp->r[0]	= 0;					/* ra = 0 */
	ssp->r[1]	= (uintptr_t)(ssp + 1);		/* Initial task sp */

	uintptr_t gp_val;
	__asm__ volatile ("mv %0, gp" : "=r"(gp_val));
	ssp->r[2]	= gp_val;				/* gp = x3 */

	tcb->tskctxb.ssp = ssp;		/* System stack pointer */
}

/*
 * Set task startup code
 *	Called by 'tk_sta_tsk()' processing.
 */
Inline void knl_setup_stacd( TCB *tcb, INT stacd )
{
	SStackFrame	*ssp;
	
	ssp = (SStackFrame*)tcb->tskctxb.ssp;

	ssp->r[9] = stacd;		/* a0 (x10) = stacd */
	ssp->r[10] = (uintptr_t)tcb->exinf;	/* a1 (x11) = exinf */
}

/*
 * Delete task contexts
 */
Inline void knl_cleanup_context( TCB *tcb )
{
	/* No processing */
}

#endif /* _SYSDEPEND_CPU_CORE_CPUTASK_ */
