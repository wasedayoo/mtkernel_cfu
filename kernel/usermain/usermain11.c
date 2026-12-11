// Mutex example: another task increments shared data without taking the lock

#include <tk/tkernel.h>
#include <tm/tmonitor.h>

LOCAL volatile UW shared_count;
LOCAL ID mtxid_count;
LOCAL ID tskid_holder;
LOCAL ID tskid_worker;

LOCAL T_CMTX cmtx_count = {
    .mtxatr  = TA_TFIFO,
    .ceilpri = 0,
};

LOCAL void task_holder(INT stacd, void *exinf);
LOCAL T_CTSK ctsk_holder = {
    .itskpri = 10,
    .stksz   = 1024,
    .task    = (FP)task_holder,
    .tskatr  = TA_HLNG | TA_RNG3,
};

LOCAL void task_worker(INT stacd, void *exinf);
LOCAL T_CTSK ctsk_worker = {
    .itskpri = 10,
    .stksz   = 1024,
    .task    = (FP)task_worker,
    .tskatr  = TA_HLNG | TA_RNG3,
};

// Keep the mutex locked until the worker has finished its increment.
LOCAL void task_holder(INT stacd, void *exinf)
{
    ER ercd;

    (void)stacd;
    (void)exinf;

    ercd = tk_loc_mtx(mtxid_count, TMO_FEVR);
    if (ercd < E_OK) {
        tm_printf((const UB *)"FAIL: tk_loc_mtx = %d\n", ercd);
        tk_ext_tsk();
    }

    tm_printf((const UB *)"holder: mutex acquired, shared_count = %u\n",
              shared_count);

    // Start the worker only after acquiring the mutex.
    ercd = tk_sta_tsk(tskid_worker, 0);
    if (ercd == E_OK) {
        // Sleeping yields the CPU but does not release the mutex.
        ercd = tk_slp_tsk(TMO_FEVR);
    }

    if (ercd < E_OK) {
        tm_printf((const UB *)"FAIL: worker start/wait = %d\n", ercd);
    } else {
        tm_printf((const UB *)"holder: mutex still held, shared_count = %u\n",
                  shared_count);
        if (shared_count == 1U) {
            tm_putstring((const UB *)
                "PASS: worker incremented without acquiring the mutex\n");
        } else {
            tm_putstring((const UB *)"FAIL: shared_count was not incremented\n");
        }
    }

    (void)tk_unl_mtx(mtxid_count);
    tm_putstring((const UB *)"holder: mutex released\n");
    (void)tk_del_mtx(mtxid_count);
    tk_ext_tsk();
}

// Intentionally ignore the mutex: it does not protect memory automatically.
LOCAL void task_worker(INT stacd, void *exinf)
{
    (void)stacd;
    (void)exinf;

    tm_putstring((const UB *)"worker: increment without tk_loc_mtx\n");
    ++shared_count;
    tm_printf((const UB *)"worker: shared_count = %u\n", shared_count);

    // Notify the holder only after updating the shared variable.
    (void)tk_wup_tsk(tskid_holder);
    tk_ext_tsk();
}

WEAK_FUNC EXPORT INT usermain(void)
{
    ER ercd;

    shared_count = 0U;
    mtxid_count = tk_cre_mtx(&cmtx_count);
    if (mtxid_count < E_OK) {
        return mtxid_count;
    }

    // Create both tasks before the holder can start the worker.
    tskid_worker = tk_cre_tsk(&ctsk_worker);
    if (tskid_worker < E_OK) {
        (void)tk_del_mtx(mtxid_count);
        return tskid_worker;
    }

    tskid_holder = tk_cre_tsk(&ctsk_holder);
    if (tskid_holder < E_OK) {
        (void)tk_del_tsk(tskid_worker);
        (void)tk_del_mtx(mtxid_count);
        return tskid_holder;
    }

    ercd = tk_sta_tsk(tskid_holder, 0);
    if (ercd < E_OK) {
        (void)tk_del_tsk(tskid_holder);
        (void)tk_del_tsk(tskid_worker);
        (void)tk_del_mtx(mtxid_count);
        return ercd;
    }

    while ((ercd = tk_del_tsk(tskid_holder)) == E_OBJ) {
        ercd = tk_dly_tsk(1U);
        if (ercd != E_OK) {
            tm_printf((const UB *)"FAIL: tk_dly_tsk = %d\n", ercd);
            return ercd;
        }
    }
    if (ercd != E_OK) {
        tm_printf((const UB *)"FAIL: tk_del_tsk(%d) = %d\n",
                  tskid_holder, ercd);
        return ercd;
    }
    while ((ercd = tk_del_tsk(tskid_worker)) == E_OBJ) {
        ercd = tk_dly_tsk(1U);
        if (ercd != E_OK) {
            tm_printf((const UB *)"FAIL: tk_dly_tsk = %d\n", ercd);
            return ercd;
        }
    }
    if (ercd != E_OK) {
        tm_printf((const UB *)"FAIL: tk_del_tsk(%d) = %d\n",
                  tskid_worker, ercd);
        return ercd;
    }
    return 0;
}
