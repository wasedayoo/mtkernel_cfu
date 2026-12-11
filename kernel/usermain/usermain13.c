#include <tk/tkernel.h>
#include <tk/syslib.h>
#include <tm/tmonitor.h>

/*
 * Exercise the existing RISC-V WaitUsec implementation.  This application
 * intentionally contains no inline CSR reads: rdtime/rdtimeh in the trace
 * must come from the support library, not from measurement code here.
 *
 * WaitUsec currently assumes a 1 MHz time counter.  SimRV uses 10 MHz, so
 * this demonstrates instruction execution, not accurate microsecond delays.
 */
WEAK_FUNC EXPORT INT usermain(void)
{
    static const UW waits[] = { 10U, 100U, 1000U };
    UINT i;

    tm_putstring((const UB *)"usermain13: WaitUsec instruction test\n");
    for (i = 0; i < sizeof(waits) / sizeof(waits[0]); i++) {
        tm_printf((const UB *)"WaitUsec(%u): begin\n", waits[i]);
        WaitUsec(waits[i]);
        tm_printf((const UB *)"WaitUsec(%u): returned\n", waits[i]);
    }
    tm_putstring((const UB *)"usermain13: PASS (all three calls returned)\n");
    return 0;
}
