

#include <tk/tkernel.h>
#include <tm/tmonitor.h>

#define WAKEUP_COUNT 3U

// Sleeping task configuration
LOCAL void task_sleep(INT stacd, void *exinf); // Entry function
LOCAL ID        tskid_sleep;                   // Task ID
LOCAL T_CTSK ctsk_sleep = {
    .itskpri = 10,                    // Initial priority
    .stksz   = 1024,                  // Stack size
    .task    = (FP)task_sleep,         // Entry function
    .tskatr  = TA_HLNG | TA_RNG3,     // Task attributes
};

// Wakeup task configuration
LOCAL void task_wakeup(INT stacd, void *exinf); // Entry function
LOCAL ID        tskid_wakeup;                   // Task ID
LOCAL T_CTSK ctsk_wakeup = {
    .itskpri = 10,                    // Initial priority
    .stksz   = 1024,                  // Stack size
    .task    = (FP)task_wakeup,        // Entry function
    .tskatr  = TA_HLNG | TA_RNG3,     // Task attributes
};

LOCAL UINT sleep_ok_count;                     // Completed wakeup count

// Sleeping task
LOCAL void task_sleep(INT stacd, void *exinf)
{
    UINT wake_count;

    (void)stacd;
    (void)exinf;

    for (wake_count = 0U; wake_count < WAKEUP_COUNT; ++wake_count) {
        tm_putstring((const UB *)"task_sleep: sleep\n");
        if (tk_slp_tsk(TMO_FEVR) == E_OK) { // Wait for wakeup
            ++sleep_ok_count;
        }
        tm_putstring((const UB *)"task_sleep: wake\n");
    }

    tk_ext_tsk();
}

// Wakeup task
LOCAL void task_wakeup(INT stacd, void *exinf)
{
    UINT wake_count;

    (void)stacd;
    (void)exinf;

    for (wake_count = 0U; wake_count < WAKEUP_COUNT; ++wake_count) {
        (void)tk_dly_tsk(1000);          // 1 s delay
        tm_putstring((const UB *)"task_wakeup: wake task_sleep\n");
        (void)tk_wup_tsk(tskid_sleep);   // Wake task_sleep
    }

    tk_ext_tsk();
}

// usermain function
WEAK_FUNC EXPORT INT usermain(void)
{
    ER ercd;

    tskid_sleep = tk_cre_tsk(&ctsk_sleep);    // Create sleeping task
    (void)tk_sta_tsk(tskid_sleep, 0);         // Start sleeping task

    tskid_wakeup = tk_cre_tsk(&ctsk_wakeup);  // Create wakeup task
    (void)tk_sta_tsk(tskid_wakeup, 0);        // Start wakeup task

    while ((ercd = tk_del_tsk(tskid_sleep)) == E_OBJ) {
        ercd = tk_dly_tsk(1U);
        if (ercd != E_OK) {
            tm_printf((const UB *)"FAIL: tk_dly_tsk = %d\n", ercd);
            return ercd;
        }
    }
    if (ercd != E_OK) {
        tm_printf((const UB *)"FAIL: tk_del_tsk(%d) = %d\n",
                  tskid_sleep, ercd);
        return ercd;
    }
    while ((ercd = tk_del_tsk(tskid_wakeup)) == E_OBJ) {
        ercd = tk_dly_tsk(1U);
        if (ercd != E_OK) {
            tm_printf((const UB *)"FAIL: tk_dly_tsk = %d\n", ercd);
            return ercd;
        }
    }
    if (ercd != E_OK) {
        tm_printf((const UB *)"FAIL: tk_del_tsk(%d) = %d\n",
                  tskid_wakeup, ercd);
        return ercd;
    }
    if (sleep_ok_count != WAKEUP_COUNT) {
        tm_printf((const UB *)"FAIL: wakeup count = %u\n", sleep_ok_count);
        return E_SYS;
    }
    tm_putstring((const UB *)"PASS: task sleep/wakeup\n");
    return 0;
}
