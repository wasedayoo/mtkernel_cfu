#include <sys/machine.h>
#ifdef CPU_CORE_RISCV

#define _in_asm_source_

#include <sys/machine.h>
#include <config.h>
#include <tk/errno.h>
#include <sys/sysdef.h>
#include <sys/knldef.h>

#include "offset.h"

	.extern Csym(knl_tmp_stack)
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

	.text
	.align 2
	.globl Csym(knl_dispatch_to_schedtsk)
	.globl Csym(knl_dispatch_entry)
	.globl Csym(knl_trap_handler)

Csym(knl_dispatch_to_schedtsk):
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

	/* Allocate the task register frame */
	addi	sp, sp, -FRAME_SIZE

	/* Save general registers x1 (ra), x3 - x31 */
	REG_S	x1, FRAME_REG(1)(sp)		/* r[0] */
	addi	a1, sp, FRAME_SIZE
	REG_S	a1, FRAME_REG(2)(sp)		/* r[1] (saved sp value) */
	REG_S	x3, FRAME_REG(3)(sp)		/* r[2] */
	REG_S	x4, FRAME_REG(4)(sp)		/* r[3] */
	REG_S	x5, FRAME_REG(5)(sp)		/* r[4] */
	REG_S	x6, FRAME_REG(6)(sp)		/* r[5] */
	REG_S	x7, FRAME_REG(7)(sp)		/* r[6] */
	REG_S	x8, FRAME_REG(8)(sp)		/* r[7] */
	REG_S	x9, FRAME_REG(9)(sp)		/* r[8] */
	REG_S	x10, FRAME_REG(10)(sp)		/* r[9] */
	REG_S	x11, FRAME_REG(11)(sp)		/* r[10] */
	REG_S	x12, FRAME_REG(12)(sp)		/* r[11] */
	REG_S	x13, FRAME_REG(13)(sp)		/* r[12] */
	REG_S	x14, FRAME_REG(14)(sp)		/* r[13] */
	REG_S	x15, FRAME_REG(15)(sp)		/* r[14] */
	REG_S	x16, FRAME_REG(16)(sp)		/* r[15] */
	REG_S	x17, FRAME_REG(17)(sp)		/* r[16] */
	REG_S	x18, FRAME_REG(18)(sp)		/* r[17] */
	REG_S	x19, FRAME_REG(19)(sp)		/* r[18] */
	REG_S	x20, FRAME_REG(20)(sp)		/* r[19] */
	REG_S	x21, FRAME_REG(21)(sp)		/* r[20] */
	REG_S	x22, FRAME_REG(22)(sp)		/* r[21] */
	REG_S	x23, FRAME_REG(23)(sp)		/* r[22] */
	REG_S	x24, FRAME_REG(24)(sp)		/* r[23] */
	REG_S	x25, FRAME_REG(25)(sp)		/* r[24] */
	REG_S	x26, FRAME_REG(26)(sp)		/* r[25] */
	REG_S	x27, FRAME_REG(27)(sp)		/* r[26] */
	REG_S	x28, FRAME_REG(28)(sp)		/* r[27] */
	REG_S	x29, FRAME_REG(29)(sp)		/* r[28] */
	REG_S	x30, FRAME_REG(30)(sp)		/* r[29] */
	REG_S	x31, FRAME_REG(31)(sp)		/* r[30] */

	/* Save PC (ra is the return address from this call) and mstatus */
	REG_S	x1, 0(sp)		/* pc */
	REG_S	a0, REG_BYTES(sp)		/* mstatus */

	/* Save SSP to ctxtsk TCB */
	la	t0, Csym(knl_ctxtsk)
	REG_L	t1, 0(t0)		/* t1 = ctxtsk */
	REG_S	sp, TCB_tskctxb(t1)		/* ctxtsk->tskctxb.ssp = sp */

	/* ctxtsk = NULL */
	REG_S	zero, 0(t0)

l_dispatch_loop:
	/* Disable interrupts */
	li	t0, 8
	csrrc	a0, mstatus, t0

	la	t0, Csym(knl_schedtsk)
	REG_L	t2, 0(t0)		/* t2 = schedtsk */
	bne	t2, zero, l_dispatch_switch

	/* Idle interrupts use the temporary stack outside the suspended frame. */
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

	/* Restore stack pointer */
	REG_L	sp, TCB_tskctxb(t2)		/* sp = schedtsk->tskctxb.ssp */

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
	/* Save context to task stack */
	/* Allocate stack frame */
	addi	sp, sp, -FRAME_SIZE

	/*
	 * Save a0 before using it to calculate the interrupted value of sp.
	 * Otherwise every interrupt returns with a0 replaced by the old sp.
	 */
	REG_S	x10, FRAME_REG(10)(sp)		/* r[9] */

	/* Save general registers x1 (ra), x3 - x31 */
	REG_S	x1, FRAME_REG(1)(sp)		/* r[0] */
	addi	a0, sp, FRAME_SIZE
	REG_S	a0, FRAME_REG(2)(sp)		/* r[1] */
	REG_S	x3, FRAME_REG(3)(sp)		/* r[2] */
	REG_S	x4, FRAME_REG(4)(sp)		/* r[3] */
	REG_S	x5, FRAME_REG(5)(sp)		/* r[4] */
	REG_S	x6, FRAME_REG(6)(sp)		/* r[5] */
	REG_S	x7, FRAME_REG(7)(sp)		/* r[6] */
	REG_S	x8, FRAME_REG(8)(sp)		/* r[7] */
	REG_S	x9, FRAME_REG(9)(sp)		/* r[8] */
	REG_S	x11, FRAME_REG(11)(sp)		/* r[10] */
	REG_S	x12, FRAME_REG(12)(sp)		/* r[11] */
	REG_S	x13, FRAME_REG(13)(sp)		/* r[12] */
	REG_S	x14, FRAME_REG(14)(sp)		/* r[13] */
	REG_S	x15, FRAME_REG(15)(sp)		/* r[14] */
	REG_S	x16, FRAME_REG(16)(sp)		/* r[15] */
	REG_S	x17, FRAME_REG(17)(sp)		/* r[16] */
	REG_S	x18, FRAME_REG(18)(sp)		/* r[17] */
	REG_S	x19, FRAME_REG(19)(sp)		/* r[18] */
	REG_S	x20, FRAME_REG(20)(sp)		/* r[19] */
	REG_S	x21, FRAME_REG(21)(sp)		/* r[20] */
	REG_S	x22, FRAME_REG(22)(sp)		/* r[21] */
	REG_S	x23, FRAME_REG(23)(sp)		/* r[22] */
	REG_S	x24, FRAME_REG(24)(sp)		/* r[23] */
	REG_S	x25, FRAME_REG(25)(sp)		/* r[24] */
	REG_S	x26, FRAME_REG(26)(sp)		/* r[25] */
	REG_S	x27, FRAME_REG(27)(sp)		/* r[26] */
	REG_S	x28, FRAME_REG(28)(sp)		/* r[27] */
	REG_S	x29, FRAME_REG(29)(sp)		/* r[28] */
	REG_S	x30, FRAME_REG(30)(sp)		/* r[29] */
	REG_S	x31, FRAME_REG(31)(sp)		/* r[30] */

	/* Save mepc and mstatus */
	csrr	t0, mepc
	REG_S	t0, 0(sp)		/* pc */
	csrr	t1, mstatus
	REG_S	t1, REG_BYTES(sp)		/* mstatus */

	/* Check trap cause */
	csrr	t2, mcause
	blt	t2, zero, l_trap_interrupt

	/* Exception Handling (e.g. faults) */
	mv	a0, sp			/* sp points to SStackFrame */
	mv	a1, t2			/* mcause */
	call	Csym(knl_exception_handler)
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

	/* Check if we should switch stack pointer to interrupt stack */
	bne	s1, zero, l_skip_sp_switch

	/* Switch to interrupt stack (knl_exc_stack) */
	mv	s2, sp			/* Save task SP in s2 */
	la	sp, Csym(knl_exc_stack)
	li	t0, EXC_STACK_SIZE
	add	sp, sp, t0

l_skip_sp_switch:
	/* Call interrupt handler passing the interrupt number */
	csrr	a0, mcause
	andi	a0, a0, 0x3ff		/* Extract interrupt number */
	call	Csym(knl_interrupt_handler)

	/* Restore stack if we switched */
	bne	s1, zero, l_skip_sp_restore
	mv	sp, s2

l_skip_sp_restore:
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

	/* Check if dispatch is required */
	bne	t4, zero, l_trap_return

	la	t0, Csym(knl_dispatch_disabled)
	lw	t1, 0(t0)
	bne	t1, zero, l_trap_return

	la	t0, Csym(knl_ctxtsk)
	REG_L	t1, 0(t0)
	la	t2, Csym(knl_schedtsk)
	REG_L	t2, 0(t2)
	beq	t1, t2, l_trap_return

	/* Yes, we need to dispatch */
	/* If ctxtsk (t1) is NULL, we don't need to save task context, just dispatch */
	beq	t1, zero, l_dispatch_loop

	/* Save the task sp to ctxtsk->tskctxb.ssp, clear ctxtsk, and jump to l_dispatch_loop */
	REG_S	sp, TCB_tskctxb(t1)		/* ctxtsk->tskctxb.ssp = sp */
	la	t0, Csym(knl_ctxtsk)
	REG_S	zero, 0(t0)
	j	l_dispatch_loop

l_trap_return:
	/* Restore PC and mstatus */
	REG_L	t0, 0(sp)		/* pc */
	csrw	mepc, t0
	REG_L	t1, REG_BYTES(sp)		/* mstatus */
	li	t0, 0x1800		/* Force MPP = 3 (Machine Mode) */
	or	t1, t1, t0
	csrw	mstatus, t1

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

	REG_L	sp, FRAME_REG(2)(sp)
	mret

#endif /* CPU_CORE_RISCV */
