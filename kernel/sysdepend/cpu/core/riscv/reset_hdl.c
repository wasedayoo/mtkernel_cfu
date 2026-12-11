#include <sys/machine.h>
#ifdef CPU_CORE_RISCV

#include <stdint.h>
#include "kernel.h"
#include "../../../sysdepend.h"
#include <tm/tmonitor.h>

/* Low level memory manager information */
EXPORT	void	*knl_lowmem_top;		/* Head of area (Low address) */
EXPORT	void	*knl_lowmem_limit;		/* End of area (High address) */

/* Exception stack */
Noinit(EXPORT UB knl_exc_stack[EXC_STACK_SIZE] __attribute__((aligned(16))));

IMPORT	const void *__data_org;
IMPORT	const void *__data_start;
IMPORT	const void *__data_end;
IMPORT	const void *__bss_start;
IMPORT	const void *__bss_end;
#if USE_NOINIT
IMPORT	const void *__noinit_end;
#endif

EXPORT void Reset_Handler(void)
{
	UW	*src, *top, *end;

	/* Startup Hardware */
	knl_startup_hw();

	/* Load .data to ram */
	src = (UW*)&__data_org;
	top = (UW*)&__data_start;
	end = (UW*)&__data_end;
	while(top != end) {
		*top++ = *src++;
	}

	/* Initialize .bss */
#if USE_NOINIT
	top = (UW*)&__noinit_end;
#else
	top = (UW*)&__bss_start;
#endif
	while (top < (UW*)&__bss_end) {
		*top++ = 0;
	}

#if USE_IMALLOC
	/* Set System memory area */
	if(INTERNAL_RAM_START > SYSTEMAREA_TOP) {
		knl_lowmem_top = (UW*)INTERNAL_RAM_START;
	} else {
		knl_lowmem_top = (UW*)SYSTEMAREA_TOP;
	}
	if((uintptr_t)knl_lowmem_top < (uintptr_t)&__bss_end) {
		knl_lowmem_top = (UW*)&__bss_end;
	}

	extern char _stack_top[];
	uintptr_t ram_end = (uintptr_t)_stack_top;
	if ((SYSTEMAREA_END != 0) && (ram_end > CNF_SYSTEMAREA_END)) {
		knl_lowmem_limit = (UW*)(SYSTEMAREA_END - EXC_STACK_SIZE);
	} else {
		knl_lowmem_limit = (UW*)(ram_end - EXC_STACK_SIZE);
	}
#endif

	/* Startup Kernel */
	main();		/* No return */
	while(1);	/* guard - infinite loops */
}

#endif /* CPU_CORE_RISCV */
