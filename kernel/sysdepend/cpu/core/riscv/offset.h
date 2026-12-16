#ifndef _OFFSET_
#define _OFFSET_

/*----------------------------------------------------------------------*/
/*	offset data in TCB						*/
/*----------------------------------------------------------------------*/

#if __riscv_xlen == 64
#define TCB_tskid	16
#define TCB_exinf	24
#define TCB_tskatr	32
#define TCB_task	40
#define TCB_tskctxb	48
#define REG_L		ld
#define REG_S		sd
#else
#define TCB_tskid	8
#define TCB_exinf	12
#define TCB_tskatr	16
#define TCB_task	20
#define TCB_tskctxb	24
#define REG_L		lw
#define REG_S		sw
#endif

#define REG_BYTES	(__riscv_xlen / 8)

#define CTXB_pc		0
#define CTXB_mstatus	REG_BYTES
#define CTXB_sp		(2 * REG_BYTES)
#define CTXB_stacd	(3 * REG_BYTES)

#define CSR_MSET_NUM	0x7c0

#endif /* _OFFSET_ */
