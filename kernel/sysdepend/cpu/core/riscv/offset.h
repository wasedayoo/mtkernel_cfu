#ifndef _OFFSET_
#define _OFFSET_

/*----------------------------------------------------------------------*/
/*	offset data in TCB						*/
/*----------------------------------------------------------------------*/

#if __riscv_xlen == 64
#define TCB_tskid	16
#define TCB_tskatr	32
#define TCB_tskctxb	48
#define TCB_state	83
#define REG_L		ld
#define REG_S		sd
#else
#define TCB_tskid	8
#define TCB_tskatr	16
#define TCB_tskctxb	24
#define TCB_state	47
#define REG_L		lw
#define REG_S		sw
#endif

#define REG_BYTES	(__riscv_xlen / 8)
#define FRAME_REG(n)	(((n) + 1) * REG_BYTES)
#define FRAME_SIZE	((33 * REG_BYTES + 15) & -16)

#define CTXB_ssp	0
#define TCB_pc		(TCB_tskctxb + REG_BYTES)
#define TCB_mstatus	(TCB_tskctxb + 2 * REG_BYTES)

#endif /* _OFFSET_ */
