#include "kernel.h"
#include "../../../sysdepend.h"

#include "cpu_task.h"

/* Temporal stack used when 'dispatch_to_schedtsk' is called */
Noinit(EXPORT UB knl_tmp_stack[TMP_STACK_SIZE] __attribute__((aligned(16))));

/* Task independent status */
EXPORT	W	knl_taskindp = 0;

static void knl_build_init_regs( TCB *tcb, uintptr_t regs[31] )
{
	UINT i;
	uintptr_t gp_val;

	for ( i = 0; i < 31; ++i ) {
		regs[i] = 0;
	}
	__asm__ volatile ("mv %0, gp" : "=r"(gp_val));
	regs[1]  = tcb->tskctxb.sp;		/* x2 (sp) */
	regs[2]  = gp_val;			/* x3 (gp) */
	regs[9]  = tcb->tskctxb.stacd;		/* x10 (a0) */
	regs[10] = (uintptr_t)tcb->exinf;	/* x11 (a1) */
}

/* ------------------------------------------------------------------------ */
/*
 * Set task register contents (Used in tk_set_reg())
 */
EXPORT void knl_set_reg( TCB *tcb, CONST T_REGS *regs, CONST T_EIT *eit, CONST T_CREGS *cregs )
{
	uintptr_t buf[31];
	UINT i;

	if ( tcb->tskctxb.pc == (uintptr_t)knl_task_start ) {
		/* Materialize initial register set before applying caller's overrides */
		knl_build_init_regs(tcb, buf);
		tcb->tskctxb.pc = (uintptr_t)tcb->task;
		if ( regs != NULL ) {
			for ( i = 0; i < 31; ++i ) {
				buf[i] = (uintptr_t)regs->r[i];
			}
		}
		if ( cregs != NULL ) {
			buf[1] = (uintptr_t)cregs->ssp;
		}
		knl_regset_set(tcb->tskid, buf);
	} else if ( regs != NULL ) {
		for ( i = 0; i < 31; ++i ) {
			buf[i] = (uintptr_t)regs->r[i];
		}
		if ( cregs != NULL ) {
			buf[1] = (uintptr_t)cregs->ssp;
		}
		knl_regset_set(tcb->tskid, buf);
	} else if ( cregs != NULL ) {
		knl_regset_get(tcb->tskid, buf);
		buf[1] = (uintptr_t)cregs->ssp;
		knl_regset_set(tcb->tskid, buf);
	}

	if ( eit != NULL ) {
		tcb->tskctxb.pc = (uintptr_t)eit->pc;
		tcb->tskctxb.mstatus = (uintptr_t)eit->mstatus;
	}
}

/* ------------------------------------------------------------------------ */
/*
 * Get task register contents (Used in tk_get_reg())
 */
EXPORT void knl_get_reg( TCB *tcb, T_REGS *regs, T_EIT *eit, T_CREGS *cregs )
{
	uintptr_t buf[31];
	UINT i;

	if ( tcb->tskctxb.pc == (uintptr_t)knl_task_start ) {
		if ( regs != NULL || cregs != NULL ) {
			knl_build_init_regs(tcb, buf);
		}
		if ( regs != NULL ) {
			for ( i = 0; i < 31; ++i ) {
				regs->r[i] = buf[i];
			}
		}
		if ( eit != NULL ) {
			eit->pc      = (void*)tcb->task;
			eit->mstatus = tcb->tskctxb.mstatus;
		}
		if ( cregs != NULL ) {
			cregs->ssp = (void*)buf[1];
		}
		return;
	}

	if ( regs != NULL || cregs != NULL ) {
		knl_regset_get(tcb->tskid, buf);
		if ( regs != NULL ) {
			for ( i = 0; i < 31; ++i ) {
				regs->r[i] = buf[i];
			}
		}
		if ( cregs != NULL ) {
			cregs->ssp = (void*)buf[1];
		}
	}

	if ( eit != NULL ) {
		eit->pc      = (void*)tcb->tskctxb.pc;
		eit->mstatus = tcb->tskctxb.mstatus;
	}
}

/* ----------------------------------------------------------------------- */
/*
 *	Task dispatcher startup
 */
EXPORT void knl_force_dispatch( void )
{
	extern void knl_dispatch_to_schedtsk(void);
	asm volatile("j knl_dispatch_to_schedtsk");
}

EXPORT void knl_dispatch( void )
{
	extern void knl_dispatch_entry(void);
	/* Preserve ra so dispatch.S can resume at knl_dispatch()'s caller. */
	asm volatile("tail knl_dispatch_entry");
}
