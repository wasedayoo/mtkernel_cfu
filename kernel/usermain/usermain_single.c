#include <tk/tkernel.h>
#include <tm/tmonitor.h>

/* The initial task is the only task. Each delay hands control to the OS. */
EXPORT INT usermain(void)
{
	for (INT i = 1; i <= 3; ++i) {
		if (tk_dly_tsk(10) != E_OK) {
			tm_putstring((const UB *)"FAIL: tk_dly_tsk\n");
			return 1;
		}
		tm_printf((const UB *)"[Task] resumed %d/3\n", i);
	}
	tm_putstring((const UB *)"PASS: single task\n");
	return 0;
}
