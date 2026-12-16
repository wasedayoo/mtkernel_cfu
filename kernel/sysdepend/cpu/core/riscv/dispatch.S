#include <sys/machine.h>
#ifdef CPU_CORE_RISCV

#define _in_asm_source_

#include <sys/machine.h>
#include <config.h>
#include <tk/errno.h>
#include <sys/sysdef.h>
#include <sys/knldef.h>

#include "offset.h"

	.extern Csym(knl_dispatch_disabled)
	.extern Csym(knl_ctxtsk)
	.extern Csym(knl_schedtsk)
	.extern Csym(knl_lowpow_discnt)
	.extern Csym(low_pow)
	.extern Csym(knl_taskindp)
	.extern Csym(knl_int_nest)
	.extern Csym(knl_exc_stack)
	.extern Csym(knl_interrupt_handler)
	.extern Csym(knl_exception_handler)

	.section .bss
	.align 3
/*
 * Cross-set register access request block (used under IRQ-disabled section):
 *   +0  : target_set (4B)
 *   +4  : op         (4B: 0 = GET, 1 = SET)
 *   +8  : caller_set (4B)
 *   +16 : buf        (REG_BYTES)
 *   +24 : mstatus    (REG_BYTES)
 */
knl_regop_req:
	.space 32

	.text
	.align 2
	.globl Csym(knl_dispatch_to_schedtsk)
	.globl Csym(knl_dispatch_entry)
	.globl Csym(knl_task_start)
	.globl Csym(knl_regset_get)
	.globl Csym(knl_regset_set)
	.globl Csym(knl_trap_handler)

/*
 * Force dispatch (from kernel startup in set 0, or task exit in task set).
 * Traps into set 0 via ecall.
 */
Csym(knl_dispatch_to_schedtsk):
l_force_dispatch_ecall:
	ecall
	j	l_force_dispatch_ecall

/*
 * Voluntary dispatch (called from a task via tail call from knl_dispatch()).
 * Traps into set 0 without clobbering any register in the task's set.
 * When resumed via mret, executes 'ret' back to knl_dispatch()'s caller.
 */
Csym(knl_dispatch_entry):
l_dispatch_ecall:
	ecall
	ret

/*
 * Task startup stub (runs once on the task's own hardware set at first dispatch).
 * Entered with IRQ disabled (l_dispatch_switch clears MPIE when mepc == knl_task_start),
 * initializes all GPRs in this set, re-enables interrupts, and jumps to tcb->task.
 */
Csym(knl_task_start):
	.option push
	.option norelax
	la	gp, __global_pointer$
	.option pop

	li	x1, 0
	li	x4, 0
	li	x6, 0
	li	x7, 0
	li	x8, 0
	li	x9, 0
	li	x12, 0
	li	x13, 0
	li	x14, 0
	li	x15, 0
	li	x16, 0
	li	x17, 0
	li	x18, 0
	li	x19, 0
	li	x20, 0
	li	x21, 0
	li	x22, 0
	li	x23, 0
	li	x24, 0
	li	x25, 0
	li	x26, 0
	li	x27, 0
	li	x28, 0
	li	x29, 0
	li	x30, 0
	li	x31, 0

	la	t0, Csym(knl_ctxtsk)
	REG_L	t0, 0(t0)
	REG_L	sp, (TCB_tskctxb + CTXB_sp)(t0)
	REG_L	a0, (TCB_tskctxb + CTXB_stacd)(t0)
	REG_L	a1, TCB_exinf(t0)
	REG_L	t1, TCB_task(t0)
	li	t0, 0

	/* Enable interrupts (MIE = 1) and enter task function atomically */
	csrsi	mstatus, 8
	jr	t1

/*
 * Cross-set register read/write via ecall/mret stubs + mscratch CSR.
 *   void knl_regset_get(ID tskid [a0], uintptr_t *buf [a1])
 *   void knl_regset_set(ID tskid [a0], const uintptr_t *buf [a1])
 */
Csym(knl_regset_get):
	li	a2, 0
	j	l_regset_common

Csym(knl_regset_set):
	li	a2, 1

l_regset_common:
	csrrci	t0, mstatus, 8		/* Disable IRQ and save old mstatus */
	csrr	t2, CSR_MSET_NUM
	srli	t2, t2, 4		/* caller_set = mset[7:4] */

	la	t1, knl_regop_req
	sw	a0, 0(t1)		/* target_set */
	sw	a2, 4(t1)		/* op (0=GET, 1=SET) */
	sw	t2, 8(t1)		/* caller_set */
	REG_S	a1, 16(t1)		/* buf */
	REG_S	t0, 24(t1)		/* caller mstatus */

l_regop_ecall:
	ecall

	la	t1, knl_regop_req
	REG_L	t0, 24(t1)
	andi	t0, t0, 8
	csrrs	zero, mstatus, t0	/* Restore caller's MIE */
	ret

/* Target-set stub: save x1..x31 to buf without modifying any register in target set */
l_stub_get_reg:
	csrrw	t0, mscratch, t0	/* t0 = &buf, mscratch = target's original t0 (x5) */
	REG_S	x1,  ( 0 * REG_BYTES)(t0)
	REG_S	x2,  ( 1 * REG_BYTES)(t0)
	REG_S	x3,  ( 2 * REG_BYTES)(t0)
	REG_S	x4,  ( 3 * REG_BYTES)(t0)
	REG_S	x6,  ( 5 * REG_BYTES)(t0)
	REG_S	x7,  ( 6 * REG_BYTES)(t0)
	REG_S	x8,  ( 7 * REG_BYTES)(t0)
	REG_S	x9,  ( 8 * REG_BYTES)(t0)
	REG_S	x10, ( 9 * REG_BYTES)(t0)
	REG_S	x11, (10 * REG_BYTES)(t0)
	REG_S	x12, (11 * REG_BYTES)(t0)
	REG_S	x13, (12 * REG_BYTES)(t0)
	REG_S	x14, (13 * REG_BYTES)(t0)
	REG_S	x15, (14 * REG_BYTES)(t0)
	REG_S	x16, (15 * REG_BYTES)(t0)
	REG_S	x17, (16 * REG_BYTES)(t0)
	REG_S	x18, (17 * REG_BYTES)(t0)
	REG_S	x19, (18 * REG_BYTES)(t0)
	REG_S	x20, (19 * REG_BYTES)(t0)
	REG_S	x21, (20 * REG_BYTES)(t0)
	REG_S	x22, (21 * REG_BYTES)(t0)
	REG_S	x23, (22 * REG_BYTES)(t0)
	REG_S	x24, (23 * REG_BYTES)(t0)
	REG_S	x25, (24 * REG_BYTES)(t0)
	REG_S	x26, (25 * REG_BYTES)(t0)
	REG_S	x27, (26 * REG_BYTES)(t0)
	REG_S	x28, (27 * REG_BYTES)(t0)
	REG_S	x29, (28 * REG_BYTES)(t0)
	REG_S	x30, (29 * REG_BYTES)(t0)
	REG_S	x31, (30 * REG_BYTES)(t0)
	csrr	t1, mscratch		/* t1 = target's original t0 (x5) */
	REG_S	t1,  ( 4 * REG_BYTES)(t0)
	REG_L	t1,  ( 5 * REG_BYTES)(t0)
	csrr	t0, mscratch		/* restore target's original t0 (x5) */
	j	l_regop_done_ecall

/* Target-set stub: load x1..x31 from buf */
l_stub_set_reg:
	csrr	t0, mscratch		/* t0 = &buf */
	REG_L	x1,  ( 0 * REG_BYTES)(t0)
	REG_L	x2,  ( 1 * REG_BYTES)(t0)
	REG_L	x3,  ( 2 * REG_BYTES)(t0)
	REG_L	x4,  ( 3 * REG_BYTES)(t0)
	REG_L	x6,  ( 5 * REG_BYTES)(t0)
	REG_L	x7,  ( 6 * REG_BYTES)(t0)
	REG_L	x8,  ( 7 * REG_BYTES)(t0)
	REG_L	x9,  ( 8 * REG_BYTES)(t0)
	REG_L	x10, ( 9 * REG_BYTES)(t0)
	REG_L	x11, (10 * REG_BYTES)(t0)
	REG_L	x12, (11 * REG_BYTES)(t0)
	REG_L	x13, (12 * REG_BYTES)(t0)
	REG_L	x14, (13 * REG_BYTES)(t0)
	REG_L	x15, (14 * REG_BYTES)(t0)
	REG_L	x16, (15 * REG_BYTES)(t0)
	REG_L	x17, (16 * REG_BYTES)(t0)
	REG_L	x18, (17 * REG_BYTES)(t0)
	REG_L	x19, (18 * REG_BYTES)(t0)
	REG_L	x20, (19 * REG_BYTES)(t0)
	REG_L	x21, (20 * REG_BYTES)(t0)
	REG_L	x22, (21 * REG_BYTES)(t0)
	REG_L	x23, (22 * REG_BYTES)(t0)
	REG_L	x24, (23 * REG_BYTES)(t0)
	REG_L	x25, (24 * REG_BYTES)(t0)
	REG_L	x26, (25 * REG_BYTES)(t0)
	REG_L	x27, (26 * REG_BYTES)(t0)
	REG_L	x28, (27 * REG_BYTES)(t0)
	REG_L	x29, (28 * REG_BYTES)(t0)
	REG_L	x30, (29 * REG_BYTES)(t0)
	REG_L	x31, (30 * REG_BYTES)(t0)
	REG_L	t0,  ( 4 * REG_BYTES)(t0)
l_regop_done_ecall:
	ecall

l_dispatch_loop:
	/* Disable interrupts */
	li	t0, 8
	csrrc	zero, mstatus, t0

	la	t0, Csym(knl_schedtsk)
	REG_L	t2, 0(t0)		/* t2 = schedtsk */
	bne	t2, zero, l_dispatch_switch

	/* No runnable task: idle on set 0 using kernel stack */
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
	/* Switch to schedtsk (t2) */
	la	t0, Csym(knl_ctxtsk)
	REG_S	t2, 0(t0)		/* ctxtsk = schedtsk */

	/* Restore mepc and mstatus from schedtsk->tskctxb */
	REG_L	t0, (TCB_tskctxb + CTXB_pc)(t2)
	csrw	mepc, t0
	REG_L	t1, (TCB_tskctxb + CTXB_mstatus)(t2)
	li	t3, 0x1800		/* Force MPP = 3 (Machine Mode) */
	or	t1, t1, t3
	/* Run knl_task_start atomically with IRQ disabled (MPIE = 0) */
	la	t3, Csym(knl_task_start)
	bne	t0, t3, 1f
	li	t3, ~0x80
	and	t1, t1, t3
1:
	csrw	mstatus, t1

	/* Enable dispatch */
	la	t0, Csym(knl_dispatch_disabled)
	sw	zero, 0(t0)

	/* Reserve next_set = schedtsk->tskid and switch on mret */
	lw	t0, TCB_tskid(t2)
	csrw	CSR_MSET_NUM, t0
	mret

	.p2align 2
Csym(knl_trap_handler):
	/*
	 * Fast path for cross-set register access stubs.
	 * Uses only t0-t2 (never touches sp or s0-s11), so callers on set 0 also work.
	 */
	csrr	t2, mcause
	li	t0, 11
	bne	t2, t0, l_trap_normal

	csrr	t0, mepc
	la	t1, l_regop_ecall
	beq	t0, t1, l_ecall_regop

	la	t1, l_regop_done_ecall
	beq	t0, t1, l_ecall_regop_done

l_trap_normal:
	/*
	 * Hardware has switched to set 0 (nested interrupts are disabled).
	 * Reset kernel sp to top of knl_exc_stack; gp stays resident in set 0.
	 */
	la	sp, Csym(knl_exc_stack)
	li	t0, EXC_STACK_SIZE
	add	sp, sp, t0

	/* Check trap cause */
	blt	t2, zero, l_trap_interrupt

	/* Check for M-mode ECALL (mcause == 11) */
	li	t0, 11
	bne	t2, t0, l_trap_exception

	csrr	t0, mepc
	la	t1, l_dispatch_ecall
	beq	t0, t1, l_ecall_dispatch

	la	t1, l_force_dispatch_ecall
	beq	t0, t1, l_ecall_force_dispatch

l_trap_exception:
	/* Unexpected synchronous exception */
	mv	a0, sp
	mv	a1, t2
	call	Csym(knl_exception_handler)
	j	l_trap_exception

l_ecall_regop:
	la	t1, knl_regop_req
	REG_L	t0, 16(t1)		/* buf */
	csrw	mscratch, t0
	lw	t0, 4(t1)		/* op: 0=GET, 1=SET */
	la	t2, l_stub_get_reg
	beq	t0, zero, 1f
	la	t2, l_stub_set_reg
1:
	csrw	mepc, t2
	li	t0, 0x1800		/* MPP = 3, MPIE = 0 */
	csrw	mstatus, t0
	lw	t0, 0(t1)		/* target_set */
	csrw	CSR_MSET_NUM, t0
	mret

l_ecall_regop_done:
	la	t1, knl_regop_req
	la	t0, l_regop_ecall
	addi	t0, t0, 4
	csrw	mepc, t0
	li	t0, 0x1800		/* MPP = 3, MPIE = 0 (caller restores MIE) */
	csrw	mstatus, t0
	lw	t0, 8(t1)		/* caller_set */
	csrw	CSR_MSET_NUM, t0
	mret

l_ecall_dispatch:
	/* Save resume PC (mepc + 4 -> ret) and mstatus to ctxtsk->tskctxb */
	addi	t0, t0, 4
	csrr	t1, mstatus
	la	t2, Csym(knl_ctxtsk)
	REG_L	t3, 0(t2)		/* t3 = knl_ctxtsk */
	beq	t3, zero, l_dispatch_loop
	REG_S	t0, (TCB_tskctxb + CTXB_pc)(t3)
	REG_S	t1, (TCB_tskctxb + CTXB_mstatus)(t3)
	REG_S	zero, 0(t2)		/* knl_ctxtsk = NULL */
	j	l_dispatch_loop

l_ecall_force_dispatch:
	/* knl_dispatch_disabled = DDS_DISABLE_IMPLICIT */
	la	t0, Csym(knl_dispatch_disabled)
	li	t1, 1
	sw	t1, 0(t0)

	la	t2, Csym(knl_ctxtsk)
	REG_S	zero, 0(t2)
	j	l_dispatch_loop

l_trap_interrupt:
	/* Keep interrupted mepc and mstatus in set-0 callee-saved registers */
	csrr	s0, mepc
	csrr	s1, mstatus

	/* Enter task independent mode */
	la	t0, Csym(knl_taskindp)
	lw	t1, 0(t0)
	addi	t1, t1, 1
	sw	t1, 0(t0)

	/* Increment nested count */
	la	t3, Csym(knl_int_nest)
	lw	t4, 0(t3)
	addi	t5, t4, 1
	sw	t5, 0(t3)

	/* Call interrupt handler passing the interrupt number */
	csrr	a0, mcause
	andi	a0, a0, 0x3ff
	call	Csym(knl_interrupt_handler)

	/* Decrement nest count */
	la	t3, Csym(knl_int_nest)
	lw	t4, 0(t3)
	addi	t4, t4, -1
	sw	t4, 0(t3)

	/* Decrement task independent counter */
	la	t0, Csym(knl_taskindp)
	lw	t1, 0(t0)
	addi	t1, t1, -1
	sw	t1, 0(t0)

	/* If interrupted while idle (ctxtsk == NULL), return to dispatch loop */
	la	t0, Csym(knl_ctxtsk)
	REG_L	t1, 0(t0)
	beq	t1, zero, l_dispatch_loop

	/* Check if dispatch is required */
	bne	t4, zero, l_trap_return

	la	t2, Csym(knl_dispatch_disabled)
	lw	t2, 0(t2)
	bne	t2, zero, l_trap_return

	la	t2, Csym(knl_schedtsk)
	REG_L	t2, 0(t2)
	beq	t1, t2, l_trap_return

	/* Dispatch required: save mepc and mstatus to ctxtsk->tskctxb */
	REG_S	s0, (TCB_tskctxb + CTXB_pc)(t1)
	REG_S	s1, (TCB_tskctxb + CTXB_mstatus)(t1)
	REG_S	zero, 0(t0)		/* knl_ctxtsk = NULL */
	j	l_dispatch_loop

l_trap_return:
	/* Return directly to the interrupted task (t1 = knl_ctxtsk) */
	csrw	mepc, s0
	li	t0, 0x1800		/* Force MPP = 3 (Machine Mode) */
	or	t2, s1, t0
	csrw	mstatus, t2
	lw	t0, TCB_tskid(t1)
	csrw	CSR_MSET_NUM, t0
	mret

#endif /* CPU_CORE_RISCV */
