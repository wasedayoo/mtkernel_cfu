#ifndef _SYSDEPEND_CPU_CORE_CPUTASK_
#define _SYSDEPEND_CPU_CORE_CPUTASK_

#include <stddef.h>
#include <stdint.h>
#include "offset.h"

_Static_assert(offsetof(TCB, tskid) == TCB_tskid, "dispatch TCB tskid offset");
_Static_assert(sizeof(((TCB *)0)->tskid) == 4, "dispatch TCB tskid size");
_Static_assert(offsetof(TCB, exinf) == TCB_exinf, "dispatch TCB exinf offset");
_Static_assert(offsetof(TCB, task) == TCB_task, "dispatch TCB task offset");
_Static_assert(offsetof(TCB, tskctxb) == TCB_tskctxb, "dispatch TCB tskctxb offset");
_Static_assert(offsetof(CTXB, pc) == CTXB_pc, "dispatch CTXB pc offset");
_Static_assert(offsetof(CTXB, mstatus) == CTXB_mstatus, "dispatch CTXB mstatus offset");
_Static_assert(offsetof(CTXB, sp) == CTXB_sp, "dispatch CTXB sp offset");
_Static_assert(offsetof(CTXB, stacd) == CTXB_stacd, "dispatch CTXB stacd offset");

/*
 * Create initial context for task startup
 *	Call from 'make_dormant()'
 *	Only writes TCB memory so self-exit in tk_ext_tsk() never touches its live set.
 *	Actual GPR initialization runs in knl_task_start on first dispatch.
 */
Inline void knl_setup_context( TCB *tcb )
{
	tcb->tskctxb.pc      = (uintptr_t)knl_task_start;
	tcb->tskctxb.mstatus = 0x1880;			/* MPP = 3 (Machine Mode), MPIE = 1 */
	tcb->tskctxb.sp      = (uintptr_t)tcb->isstack & ~(uintptr_t)15;
	tcb->tskctxb.stacd   = 0;
}

/*
 * Set task startup code
 *	Called by 'tk_sta_tsk()' processing (target task is DORMANT, never self).
 */
Inline void knl_setup_stacd( TCB *tcb, INT stacd )
{
	tcb->tskctxb.stacd = (uintptr_t)stacd;
	if ( tcb->tskctxb.pc != (uintptr_t)knl_task_start ) {
		/* Task registers were already materialized (e.g. via tk_set_reg while DORMANT) */
		uintptr_t buf[31];
		knl_regset_get(tcb->tskid, buf);
		buf[9]  = (uintptr_t)stacd;		/* a0 (x10) */
		buf[10] = (uintptr_t)tcb->exinf;	/* a1 (x11) */
		knl_regset_set(tcb->tskid, buf);
	}
}

/*
 * Delete task contexts
 */
Inline void knl_cleanup_context( TCB *tcb )
{
	(void)tcb;
}

#endif /* _SYSDEPEND_CPU_CORE_CPUTASK_ */
