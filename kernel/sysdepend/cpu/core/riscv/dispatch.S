#include <sys/machine.h>
#ifdef CPU_CORE_RISCV

#define _in_asm_source_

#include <sys/machine.h>
#include <config.h>
#include <tk/errno.h>
#include <sys/sysdef.h>
#include <sys/knldef.h>

#include "offset.h"
#include "regset.h"

	.extern Csym(knl_tmp_stack)
	.extern Csym(knl_dispatch_disabled)
	.extern Csym(knl_ctxtsk)
	.extern Csym(knl_schedtsk)
	.extern Csym(knl_lowpow_discnt)
	.extern Csym(low_pow)
	.extern Csym(knl_taskindp)
	.extern Csym(knl_int_nest)
	.extern Csym(knl_interrupt_handler)
	.extern Csym(knl_exception_handler)

	.text
	.align 2
	.globl Csym(knl_dispatch_to_schedtsk)
	.globl Csym(knl_dispatch_entry)
	.globl Csym(knl_trap_handler)

Csym(knl_dispatch_to_schedtsk):
	SELECT_DISPATCH_SET
	/* Set temporal stack */
	la	sp, Csym(knl_tmp_stack)
	li	t0, TMP_STACK_SIZE
	add	sp, sp, t0

	/* knl_dispatch_disabled = DDS_DISABLE_IMPLICIT */
	la	t0, Csym(knl_dispatch_disabled)
	li	t1, 1
	sw	t1, 0(t0)

	/* ctxtsk = NULL */
	la	t0, Csym(knl_ctxtsk)
	REG_S	zero, 0(t0)

	j	l_dispatch_loop

Csym(knl_dispatch_entry):
	/* Disable interrupts and get old mstatus in a0 */
	li	t0, 8			/* MIE bit is 8 */
	csrrc	a0, mstatus, t0

	/* Save the return PC and the original mstatus in the task's TCB. */
	la	t0, Csym(knl_ctxtsk)
	REG_L	t1, 0(t0)
	REG_S	ra, TCB_pc(t1)
	REG_S	a0, TCB_mstatus(t1)
	REG_S	zero, 0(t0)		/* ctxtsk = NULL */

l_select_dispatch_set:
	/* Normal dispatch and preemption leave knl_dispatch_disabled unchanged. */
	SELECT_DISPATCH_SET

l_dispatch_loop:
	/* Disable interrupts */
	li	t0, 8
	csrrc	a0, mstatus, t0

	la	t0, Csym(knl_schedtsk)
	REG_L	t2, 0(t0)		/* t2 = schedtsk */
	bne	t2, zero, l_dispatch_switch

	/* An interrupt can leave idle without returning through low_pow. */
	la	sp, Csym(knl_tmp_stack) + TMP_STACK_SIZE

	/* No task to run, go to low power mode */
	la	t3, Csym(knl_lowpow_discnt)
	lw	t3, 0(t3)
	bne	t3, zero, l_no_lowpow

	/* Enable interrupts before low_pow to allow wake-up */
	li	t0, 8
	csrrs	x0, mstatus, t0
	call	Csym(low_pow)
	j	l_dispatch_loop

l_no_lowpow:
	li	t0, 8
	csrrs	x0, mstatus, t0
	wfi
	j	l_dispatch_loop

l_dispatch_switch:
	/* Switch to schedtsk */
	la	t0, Csym(knl_ctxtsk)
	REG_S	t2, 0(t0)		/* ctxtsk = schedtsk */
	lw	t1, TCB_tskid(t2)	/* ID is 32 bits on both RV32 and RV64 */

	/* Only a newly started task has a stack frame to load. */
	REG_L	t0, TCB_tskctxb(t2)
	bnez	t0, l_first_start

	/* Restore both CSRs on the dispatch set without touching the task GPRs. */
	REG_L	t0, TCB_pc(t2)
	csrw	mepc, t0
	REG_L	t0, TCB_mstatus(t2)
	andi	t0, t0, -9		/* Keep MIE clear until mret */
	csrw	mstatus, t0
	la	t0, Csym(knl_dispatch_disabled)
	sw	zero, 0(t0)
	SELECT_TASK_SET(t1)
	mret

l_first_start:
	SELECT_TASK_SET(t1)
	la	t0, Csym(knl_ctxtsk)
	REG_L	t2, 0(t0)

	/* Restore stack pointer */
	REG_L	sp, TCB_tskctxb(t2)		/* sp = schedtsk->tskctxb.ssp */
	REG_S	zero, TCB_tskctxb(t2)		/* Initial frame consumed */

	/* Restore mepc and mstatus */
	REG_L	t0, 0(sp)		/* pc */
	csrw	mepc, t0
	REG_L	t0, REG_BYTES(sp)		/* mstatus */
	li	t1, 0x1800		/* Force MPP = 3 (Machine Mode) */
	or	t0, t0, t1
	csrw	mstatus, t0

	/* Enable dispatch */
	la	t0, Csym(knl_dispatch_disabled)
	sw	zero, 0(t0)

	/* Restore registers */
	REG_L	x1, FRAME_REG(1)(sp)
	REG_L	x3, FRAME_REG(3)(sp)
	REG_L	x4, FRAME_REG(4)(sp)
	REG_L	x5, FRAME_REG(5)(sp)
	REG_L	x6, FRAME_REG(6)(sp)
	REG_L	x7, FRAME_REG(7)(sp)
	REG_L	x8, FRAME_REG(8)(sp)
	REG_L	x9, FRAME_REG(9)(sp)
	REG_L	x10, FRAME_REG(10)(sp)
	REG_L	x11, FRAME_REG(11)(sp)
	REG_L	x12, FRAME_REG(12)(sp)
	REG_L	x13, FRAME_REG(13)(sp)
	REG_L	x14, FRAME_REG(14)(sp)
	REG_L	x15, FRAME_REG(15)(sp)
	REG_L	x16, FRAME_REG(16)(sp)
	REG_L	x17, FRAME_REG(17)(sp)
	REG_L	x18, FRAME_REG(18)(sp)
	REG_L	x19, FRAME_REG(19)(sp)
	REG_L	x20, FRAME_REG(20)(sp)
	REG_L	x21, FRAME_REG(21)(sp)
	REG_L	x22, FRAME_REG(22)(sp)
	REG_L	x23, FRAME_REG(23)(sp)
	REG_L	x24, FRAME_REG(24)(sp)
	REG_L	x25, FRAME_REG(25)(sp)
	REG_L	x26, FRAME_REG(26)(sp)
	REG_L	x27, FRAME_REG(27)(sp)
	REG_L	x28, FRAME_REG(28)(sp)
	REG_L	x29, FRAME_REG(29)(sp)
	REG_L	x30, FRAME_REG(30)(sp)
	REG_L	x31, FRAME_REG(31)(sp)

	/* Deallocate stack frame */
	REG_L	sp, FRAME_REG(2)(sp)
	mret

	.p2align 2
Csym(knl_trap_handler):
	/* The interrupt set has its own sp and gp. */
	SELECT_IRQ_SET
	csrr	a1, mcause
	blt	a1, zero, l_trap_interrupt

	/* Supply the exception handler with the saved PC and status. */
	addi	sp, sp, -FRAME_SIZE
	csrr	t3, mepc
	REG_S	t3, 0(sp)
	csrr	t3, mstatus
	REG_S	t3, REG_BYTES(sp)
	mv	a0, sp
	call	Csym(knl_exception_handler)
	REG_L	t3, 0(sp)
	csrw	mepc, t3
	REG_L	t3, REG_BYTES(sp)
	addi	sp, sp, FRAME_SIZE
	csrw	mstatus, t3
	j	l_trap_return

l_trap_interrupt:
	/* Enter task independent mode */
	la	t0, Csym(knl_taskindp)
	lw	t1, 0(t0)
	addi	t1, t1, 1
	sw	t1, 0(t0)

	/* Increment nested count */
	la	t3, Csym(knl_int_nest)
	lw	t4, 0(t3)
	mv	s1, t4			/* Save old nest count in s1 */
	addi	t5, t4, 1
	sw	t5, 0(t3)

	/* Call interrupt handler passing the interrupt number */
	andi	a0, a1, 0x3ff
	call	Csym(knl_interrupt_handler)

	/* Decrement nest count */
	la	t3, Csym(knl_int_nest)
	lw	t4, 0(t3)
	addi	t4, t4, -1
	sw	t4, 0(t3)

	/* Leave task independent mode */
	la	t0, Csym(knl_taskindp)
	lw	t1, 0(t0)
	addi	t1, t1, -1
	sw	t1, 0(t0)

	la	t0, Csym(knl_dispatch_disabled)
	lw	t1, 0(t0)
	bnez	t1, l_trap_return

	la	t0, Csym(knl_ctxtsk)
	REG_L	t1, 0(t0)
	la	t2, Csym(knl_schedtsk)
	REG_L	t2, 0(t2)
	beq	t1, t2, l_trap_return

	/* An idle wake-up has no interrupted task to save. */
	beqz	t1, l_select_dispatch_set

	/* Save the return state only when suspending the interrupted task. */
	csrr	t3, mepc
	REG_S	t3, TCB_pc(t1)
	csrr	t3, mstatus
	REG_S	t3, TCB_mstatus(t1)
	REG_S	zero, 0(t0)		/* ctxtsk = NULL */
	j	l_select_dispatch_set

l_trap_return:
	/* Non-nested handlers leave mepc and the mret status bits intact. */
	la	t0, Csym(knl_ctxtsk)
	REG_L	t0, 0(t0)
	beqz	t0, l_return_idle
	lw	t1, TCB_tskid(t0)
	SELECT_TASK_SET(t1)
	mret

l_return_idle:
	SELECT_DISPATCH_SET
	mret

#endif /* CPU_CORE_RISCV */
