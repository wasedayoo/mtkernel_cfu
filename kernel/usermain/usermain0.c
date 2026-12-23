// SimRV task example

#include <tk/tkernel.h>
#include <tm/tmonitor.h>

#define RUN_TIME_MS 20000U

LOCAL ER task_result[3] = { E_TMOUT, E_TMOUT, E_TMOUT };

// Task 1 configuration
LOCAL void task1_main(INT stacd, void *exinf); // Entry function
LOCAL T_CTSK ctsk_task1 = {
    .itskpri = 10,                    // Initial priority
    .stksz   = 1024,                  // Stack size
    .task    = (FP)task1_main,        // Entry function
    .tskatr  = TA_HLNG | TA_RNG3,     // Task attributes
};

// Task 2 configuration
LOCAL void task2_main(INT stacd, void *exinf); // Entry function
LOCAL T_CTSK ctsk_task2 = {
    .itskpri = 10,                    // Initial priority
    .stksz   = 1024,                  // Stack size
    .task    = (FP)task2_main,        // Entry function
    .tskatr  = TA_HLNG | TA_RNG3,     // Task attributes
};

// Task 3 configuration
LOCAL void task3_main(INT stacd, void *exinf); // Entry function
LOCAL T_CTSK ctsk_task3 = {
    .itskpri = 10,                    // Initial priority
    .stksz   = 1024,                  // Stack size
    .task    = (FP)task3_main,        // Entry function
    .tskatr  = TA_HLNG | TA_RNG3,     // Task attributes
};

// Shorten the final wait if the next period would exceed the 20 s run time.
LOCAL ER run_periodic_task(const UB *name, RELTIM period_ms)
{
    RELTIM remaining_ms = RUN_TIME_MS;

    while (remaining_ms > 0U) {
        RELTIM wait_ms = remaining_ms < period_ms ? remaining_ms : period_ms;
        tm_putstring(name);
        // The kernel adds one timer tick to each relative delay.
        ER ercd = tk_dly_tsk(wait_ms - CNF_TIMER_PERIOD);
        if (ercd != E_OK) {
            return ercd;
        }
        remaining_ms -= wait_ms;
    }
    return E_OK;
}

// Task 1
LOCAL void task1_main(INT stacd, void *exinf)
{
    (void)stacd;
    (void)exinf;

    task_result[0] = run_periodic_task((const UB *)"task1\n", 1000U);
    tk_ext_tsk();
}

// Task 2
LOCAL void task2_main(INT stacd, void *exinf)
{
    (void)stacd;
    (void)exinf;

    task_result[1] = run_periodic_task((const UB *)"task2\n", 2000U);
    tk_ext_tsk();
}

// Task 3
LOCAL void task3_main(INT stacd, void *exinf)
{
    (void)stacd;
    (void)exinf;

    task_result[2] = run_periodic_task((const UB *)"task3\n", 3000U);
    tk_ext_tsk();
}

// usermain function
WEAK_FUNC EXPORT INT usermain(void)
{
    const T_CTSK *tasks[] = { &ctsk_task1, &ctsk_task2, &ctsk_task3 };
    ID tskid[3];
    ER ercd;

    for (INT i = 0; i < 3; ++i) {
        tskid[i] = tk_cre_tsk(tasks[i]);
        if (tskid[i] < 0) {
            tm_printf((const UB *)"FAIL: tk_cre_tsk for task%d = %d\n", i + 1, tskid[i]);
            return tskid[i];
        }
        ercd = tk_sta_tsk(tskid[i], 0);
        if (ercd != E_OK) {
            tm_printf((const UB *)"FAIL: tk_sta_tsk for task%d = %d\n", i + 1, ercd);
            return ercd;
        }
    }

    // A task can be deleted only after it has exited.
    for (INT i = 0; i < 3; ++i) {
        while ((ercd = tk_del_tsk(tskid[i])) == E_OBJ) {
            ercd = tk_dly_tsk(1U);
            if (ercd != E_OK) {
                tm_printf((const UB *)"FAIL: tk_dly_tsk = %d\n", ercd);
                return ercd;
            }
        }
        if (ercd != E_OK) {
            tm_printf((const UB *)"FAIL: tk_del_tsk(%d) = %d\n", tskid[i], ercd);
            return ercd;
        }
        if (task_result[i] != E_OK) {
            tm_printf((const UB *)"FAIL: task%d delay = %d\n", i + 1, task_result[i]);
            return task_result[i];
        }
    }
    tm_putstring((const UB *)"PASS: three tasks ran for 20 seconds\n");
    return 0;
}
