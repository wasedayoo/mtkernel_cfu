#include <tk/tkernel.h>
#include <tm/tmonitor.h>

LOCAL ID mtxid_first;
LOCAL ID mtxid_second;
LOCAL ID tskid_first;
LOCAL ID tskid_second;

LOCAL T_CMTX cmtx_deadlock = {
    .mtxatr  = TA_TFIFO,
    .ceilpri = 0,
};

LOCAL void task_first(INT stacd, void *exinf);
LOCAL T_CTSK ctsk_first = {
    .itskpri = 10,
    .stksz   = 1024,
    .task    = (FP)task_first,
    .tskatr  = TA_HLNG | TA_RNG3,
};

LOCAL void task_second(INT stacd, void *exinf);
LOCAL T_CTSK ctsk_second = {
    .itskpri = 9,
    .stksz   = 1024,
    .task    = (FP)task_second,
    .tskatr  = TA_HLNG | TA_RNG3,
};

LOCAL void task_first(INT stacd, void *exinf)
{
    ER ercd;

    (void)stacd;
    (void)exinf;

    ercd = tk_loc_mtx(mtxid_first, TMO_FEVR);
    if (ercd < E_OK) {
        tm_printf((const UB *)"FAIL: first task lock X = %d\n", ercd);
        tk_ext_tsk();
        return;
    }

    tm_putstring((const UB *)"first: X acquired, start higher-priority second task\n");
    ercd = tk_sta_tsk(tskid_second, 0);
    if (ercd < E_OK) {
        tm_printf((const UB *)"FAIL: second task start = %d\n", ercd);
        (void)tk_unl_mtx(mtxid_first);
        tk_ext_tsk();
        return;
    }

    tm_putstring((const UB *)"first: holding X, waiting forever for Y\n");
    ercd = tk_loc_mtx(mtxid_second, TMO_FEVR);

    tm_printf((const UB *)"FAIL: first task lock Y returned = %d\n", ercd);
    if (ercd == E_OK) {
        (void)tk_unl_mtx(mtxid_second);
    }
    (void)tk_unl_mtx(mtxid_first);
    tk_ext_tsk();
}

LOCAL void task_second(INT stacd, void *exinf)
{
    ER ercd;

    (void)stacd;
    (void)exinf;

    ercd = tk_loc_mtx(mtxid_second, TMO_FEVR);
    if (ercd < E_OK) {
        tm_printf((const UB *)"FAIL: second task lock Y = %d\n", ercd);
        tk_ext_tsk();
        return;
    }

    tm_putstring((const UB *)"second: Y acquired\n");
    tm_putstring((const UB *)"second: holding Y, waiting forever for X\n");
    ercd = tk_loc_mtx(mtxid_first, TMO_FEVR);

    tm_printf((const UB *)"FAIL: second task lock X returned = %d\n", ercd);
    if (ercd == E_OK) {
        (void)tk_unl_mtx(mtxid_first);
    }
    (void)tk_unl_mtx(mtxid_second);
    tk_ext_tsk();
}

WEAK_FUNC EXPORT INT usermain(void)
{
    ER ercd;

    mtxid_first = tk_cre_mtx(&cmtx_deadlock);
    if (mtxid_first < E_OK) {
        return mtxid_first;
    }

    mtxid_second = tk_cre_mtx(&cmtx_deadlock);
    if (mtxid_second < E_OK) {
        (void)tk_del_mtx(mtxid_first);
        return mtxid_second;
    }

    tskid_second = tk_cre_tsk(&ctsk_second);
    if (tskid_second < E_OK) {
        (void)tk_del_mtx(mtxid_second);
        (void)tk_del_mtx(mtxid_first);
        return tskid_second;
    }

    tskid_first = tk_cre_tsk(&ctsk_first);
    if (tskid_first < E_OK) {
        (void)tk_del_tsk(tskid_second);
        (void)tk_del_mtx(mtxid_second);
        (void)tk_del_mtx(mtxid_first);
        return tskid_first;
    }

    tm_putstring((const UB *)"mutex circular-wait test: intentional deadlock\n");
    ercd = tk_sta_tsk(tskid_first, 0);
    if (ercd < E_OK) {
        (void)tk_del_tsk(tskid_first);
        (void)tk_del_tsk(tskid_second);
        (void)tk_del_mtx(mtxid_second);
        (void)tk_del_mtx(mtxid_first);
        return ercd;
    }

    (void)tk_slp_tsk(TMO_FEVR);
    return 0;
}
