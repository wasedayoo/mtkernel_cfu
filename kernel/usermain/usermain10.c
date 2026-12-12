// Interrupt handler example: define, invoke, and undefine a handler

#include <tk/tkernel.h>
#include <tm/tmonitor.h>

#define TEST_INTNO 3U                         // Test interrupt number (not timer 7)

IMPORT void knl_interrupt_handler(UW intno);  // Kernel interrupt dispatcher

// Interrupt handler configuration
LOCAL volatile UINT int_count;                // Number of handler calls
LOCAL volatile UINT last_intno;               // Last received interrupt number
LOCAL void int_handler(UINT intno);           // Handler function
LOCAL T_DINT dint_test = {
    .intatr = TA_HLNG,                        // High-level language handler
    .inthdr = (FP)int_handler,                // Handler function
};

// Interrupt test task configuration
LOCAL void task_int(INT stacd, void *exinf);  // Entry function
LOCAL T_CTSK ctsk_int = {
    .itskpri = 10,                            // Initial priority
    .stksz   = 1024,                          // Stack size
    .task    = (FP)task_int,                  // Entry function
    .tskatr  = TA_HLNG | TA_RNG3,             // Task attributes
};

// Interrupt handler
LOCAL void int_handler(UINT intno)
{
    ++int_count;                              // Count handler invocation
    last_intno = intno;                       // Record interrupt number
    tk_ret_int();                             // Return from interrupt handler
}

LOCAL UINT int_ok;                            // Interrupt verification result

// Define a handler, trigger dispatch, then undefine and confirm it no longer runs
LOCAL void task_int(INT stacd, void *exinf)
{
    ER def_ercd;
    ER undef_ercd;
    UINT count_before;
    UINT count_after_invoke;
    UINT count_after_undef;

    (void)stacd;
    (void)exinf;

    count_before = int_count;
    tm_printf((const UB *)"int count before def = %u\n", count_before);

    def_ercd = tk_def_int(TEST_INTNO, &dint_test); // Register handler
    tm_putstring((const UB *)"int task: handler defined\n");

    knl_interrupt_handler(TEST_INTNO);
    count_after_invoke = int_count;
    tm_printf((const UB *)"int count after invoke = %u (intno = %u)\n",
              count_after_invoke, last_intno);

    undef_ercd = tk_def_int(TEST_INTNO, NULL); // Unregister handler
    tm_putstring((const UB *)"int task: handler undefined\n");

    knl_interrupt_handler(TEST_INTNO);        // Confirm unregistered handler does not run
    count_after_undef = int_count;
    tm_printf((const UB *)"int count after undef = %u\n", count_after_undef);

    if (def_ercd == E_OK && undef_ercd == E_OK &&
        count_before == 0U && count_after_invoke == 1U &&
        last_intno == TEST_INTNO && count_after_undef == 1U) {
        int_ok = 1U;
    }
    tk_ext_tsk();                             // Exit interrupt test task
}

// usermain function
WEAK_FUNC EXPORT INT usermain(void)
{
    ER ercd;
    ID tskid_int;

    tskid_int = tk_cre_tsk(&ctsk_int);        // Create interrupt test task
    (void)tk_sta_tsk(tskid_int, 0);           // Start interrupt test task

    while ((ercd = tk_del_tsk(tskid_int)) == E_OBJ) {
        ercd = tk_dly_tsk(1U);
        if (ercd != E_OK) {
            tm_printf((const UB *)"FAIL: tk_dly_tsk = %d\n", ercd);
            return ercd;
        }
    }
    if (ercd != E_OK) {
        tm_printf((const UB *)"FAIL: tk_del_tsk(%d) = %d\n",
                  tskid_int, ercd);
        return ercd;
    }
    if (int_ok == 0U) {
        tm_printf((const UB *)"FAIL: int count = %u\n", int_count);
        return E_SYS;
    }
    tm_putstring((const UB *)"PASS: tk_def_int define/undefine\n");
    return 0;
}
