#ifndef RISCV_REGSET_H
#define RISCV_REGSET_H

#include <config.h>

#if CNF_MAX_TSKID < 2 || CNF_MAX_TSKID > 32
#error "The processor has 33 register sets and requires two OS sets"
#endif

/* CUSTOM-1 selects set rs1 + imm without modifying the outgoing set. */
#define SELECT_SET(rs, imm)	.insn i 0x2b, 0, x0, rs, imm
#define SELECT_DISPATCH_SET	SELECT_SET(zero, CNF_MAX_TSKID)
#define SELECT_IRQ_SET		SELECT_SET(zero, (CNF_MAX_TSKID - 1))
#define SELECT_TASK_SET(id)	SELECT_SET(id, -1)

#endif /* RISCV_REGSET_H */
