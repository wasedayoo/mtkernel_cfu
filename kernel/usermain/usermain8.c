// Alarm example: run and cancel a one-shot handler

#include <tk/tkernel.h>
#include <tm/tmonitor.h>

// Alarm configuration
LOCAL volatile UINT alarm_count;              // Number of handler calls
LOCAL ID almid_test;                          // Alarm ID
LOCAL void alarm_handler(void *exinf);        // Handler function
LOCAL T_CALM calm_test = {
    .exinf  = (void *)&alarm_count,            // Handler argument
    .almatr = TA_HLNG,                        // High-level language handler
    .almhdr = (FP)alarm_handler,               // Handler function
};

// Alarm test task configuration
LOCAL void task_alarm(INT stacd, void *exinf); // Entry function
LOCAL T_CTSK ctsk_alarm = {
    .itskpri = 10,                            // Initial priority
    .stksz   = 1024,                          // Stack size
    .task    = (FP)task_alarm,                // Entry function
    .tskatr  = TA_HLNG | TA_RNG3,             // Task attributes
};

// Alarm handler (runs in a task-independent context)
LOCAL void alarm_handler(void *exinf)
{
    volatile UINT *count = (volatile UINT *)exinf;
    ++(*count);                                // Keep interrupt-side work short
}

LOCAL UINT alarm_ok;                          // Alarm verification result

// Start one alarm, then start and cancel a second alarm
LOCAL void task_alarm(INT stacd, void *exinf)
{
    UINT count_before;
    UINT count_after_first;
    UINT count_after_stop;

    (void)stacd;
    (void)exinf;
    count_before = alarm_count;
    tm_printf((const UB *)"alarm count before first alarm = %u\n", count_before);
    tm_putstring((const UB *)"alarm task: start first alarm\n");
    (void)tk_sta_alm(almid_test, 500U);         // Run handler after 500 ms
    (void)tk_dly_tsk(1000U);                    // Wait until handler has run
    count_after_first = alarm_count;
    tm_printf((const UB *)"alarm count after first alarm = %u\n", count_after_first);

    tm_putstring((const UB *)"alarm task: start second alarm\n");
    (void)tk_sta_alm(almid_test, 1000U);         // Schedule handler again
    (void)tk_dly_tsk(500U);                    // Wait less than alarm time
    (void)tk_stp_alm(almid_test);             // Cancel before it fires
    tm_putstring((const UB *)"alarm task: stop second alarm\n");

    (void)tk_dly_tsk(1000U);                    // Confirm canceled alarm does not run
    count_after_stop = alarm_count;
    tm_printf((const UB *)"alarm count after stop = %u\n", count_after_stop);

    if (count_before == 0U && count_after_first == 1U && count_after_stop == 1U) {
        alarm_ok = 1U;
    }
    (void)tk_del_alm(almid_test);             // Delete alarm
    tk_ext_tsk();                              // Exit alarm test task
}

// usermain function
WEAK_FUNC EXPORT INT usermain(void)
{
    ER ercd;
    ID tskid_alarm;

    almid_test = tk_cre_alm(&calm_test);       // Create alarm

    tskid_alarm = tk_cre_tsk(&ctsk_alarm);     // Create alarm test task
    (void)tk_sta_tsk(tskid_alarm, 0);          // Start alarm test task

    while ((ercd = tk_del_tsk(tskid_alarm)) == E_OBJ) {
        ercd = tk_dly_tsk(1U);
        if (ercd != E_OK) {
            tm_printf((const UB *)"FAIL: tk_dly_tsk = %d\n", ercd);
            return ercd;
        }
    }
    if (ercd != E_OK) {
        tm_printf((const UB *)"FAIL: tk_del_tsk(%d) = %d\n",
                  tskid_alarm, ercd);
        return ercd;
    }
    if (alarm_ok == 0U) {
        tm_printf((const UB *)"FAIL: alarm count = %u\n", alarm_count);
        return E_SYS;
    }
    tm_putstring((const UB *)"PASS: alarm start/stop\n");
    return 0;
}
