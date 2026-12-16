#ifndef _SYSDEPEND_CPU_CORE_SYSDEPEND_
#define _SYSDEPEND_CPU_CORE_SYSDEPEND_

#include <stdint.h>
#include <sys/sysdepend/cpu/core/riscv/sysdef.h>

/* Hardware register-file set CSR */
#define CSR_MSET		0x7c0

/* Reset Handler */
IMPORT void Reset_Handler(void);

/* Exception Handler */
IMPORT void knl_exception_handler(void *sp, UW mcause);

/* Dispatcher & register-set stubs */
IMPORT void knl_dispatch_entry(void);
IMPORT void knl_dispatch_to_schedtsk(void);
IMPORT void knl_task_start(void);
IMPORT void knl_regset_get(ID tskid, uintptr_t *buf);
IMPORT void knl_regset_set(ID tskid, CONST uintptr_t *buf);

/* Task context block */
typedef struct {
	uintptr_t	pc;		/* Saved resume PC (mepc) */
	uintptr_t	mstatus;	/* Saved mstatus */
	uintptr_t	sp;		/* Initial sp for knl_task_start */
	uintptr_t	stacd;		/* Initial stacd (a0) for knl_task_start */
} CTXB;

#endif /* _SYSDEPEND_CPU_CORE_SYSDEPEND_ */
