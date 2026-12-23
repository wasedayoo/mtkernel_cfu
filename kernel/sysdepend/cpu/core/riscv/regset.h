#define SELECT_TASK_SET(tskid)     .insn i 0x2b, 0, x0, tskid, -1
#define SELECT_IRQ_SET             .insn i 0x2b, 0, x0, x0, 14
#define SELECT_DISPATCH_SET        .insn i 0x2b, 0, x0, x0, 15
