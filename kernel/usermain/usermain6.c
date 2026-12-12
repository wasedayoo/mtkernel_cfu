// Message buffer example: transfer text between two tasks

#include <tk/tkernel.h>
#include <tm/tmonitor.h>

// Message buffer configuration
LOCAL ID mbfid_text;                          // Message buffer ID
LOCAL T_CMBF cmbf_text = {
    .mbfatr = TA_TFIFO,                       // FIFO waiting order
    .bufsz  = 64,                             // Internal buffer size
    .maxmsz = 32,                             // Maximum message size
};

// Receiver task configuration
LOCAL void task_receiver(INT stacd, void *exinf); // Entry function
LOCAL T_CTSK ctsk_receiver = {
    .itskpri = 10,                            // Initial priority
    .stksz   = 1024,                          // Stack size
    .task    = (FP)task_receiver,             // Entry function
    .tskatr  = TA_HLNG | TA_RNG3,             // Task attributes
};

// Sender task configuration
LOCAL void task_sender(INT stacd, void *exinf); // Entry function
LOCAL T_CTSK ctsk_sender = {
    .itskpri = 10,                            // Initial priority
    .stksz   = 1024,                          // Stack size
    .task    = (FP)task_sender,               // Entry function
    .tskatr  = TA_HLNG | TA_RNG3,             // Task attributes
};

LOCAL UINT msg_ok;                            // Message verification result

// Wait for and display one message
LOCAL void task_receiver(INT stacd, void *exinf)
{
    const UB expected[] = "message from sender task";
    UB text[32];                              // Receive buffer
    INT rcv_len;
    UINT i;

    (void)stacd;
    (void)exinf;
    tm_putstring((const UB *)"receiver: waiting for message\n");
    rcv_len = tk_rcv_mbf(mbfid_text, text, TMO_FEVR); // Wait for one message
    tm_printf((const UB *)"receiver: %s\n", text);
    if (rcv_len == (INT)sizeof(expected)) {
        msg_ok = 1U;
        for (i = 0U; i < sizeof(expected); ++i) {
            if (text[i] != expected[i]) {
                msg_ok = 0U;
                break;
            }
        }
    }
    (void)tk_del_mbf(mbfid_text);             // Delete message buffer
    tk_ext_tsk();                              // Exit receiver task
}

// Send one message after a short delay
LOCAL void task_sender(INT stacd, void *exinf)
{
    const UB text[] = "message from sender task"; // Message to send

    (void)stacd;
    (void)exinf;
    (void)tk_dly_tsk(1000U);                    // Allow receiver to enter WAIT
    tm_putstring((const UB *)"sender: send message\n");
    (void)tk_snd_mbf(mbfid_text, text, (INT)sizeof(text), TMO_FEVR); // Send text
    tk_ext_tsk();                              // Exit sender task
}

// usermain function
WEAK_FUNC EXPORT INT usermain(void)
{
    ER ercd;
    ID tskid;
    ID tskid_sender;

    mbfid_text = tk_cre_mbf(&cmbf_text);      // Create message buffer
    tskid = tk_cre_tsk(&ctsk_receiver);        // Create receiver task
    (void)tk_sta_tsk(tskid, 0);                // Start receiver task
    tskid_sender = tk_cre_tsk(&ctsk_sender);   // Create sender task
    (void)tk_sta_tsk(tskid_sender, 0);         // Start sender task

    while ((ercd = tk_del_tsk(tskid)) == E_OBJ) {
        ercd = tk_dly_tsk(1U);
        if (ercd != E_OK) {
            tm_printf((const UB *)"FAIL: tk_dly_tsk = %d\n", ercd);
            return ercd;
        }
    }
    if (ercd != E_OK) {
        tm_printf((const UB *)"FAIL: tk_del_tsk(%d) = %d\n",
                  tskid, ercd);
        return ercd;
    }
    while ((ercd = tk_del_tsk(tskid_sender)) == E_OBJ) {
        ercd = tk_dly_tsk(1U);
        if (ercd != E_OK) {
            tm_printf((const UB *)"FAIL: tk_dly_tsk = %d\n", ercd);
            return ercd;
        }
    }
    if (ercd != E_OK) {
        tm_printf((const UB *)"FAIL: tk_del_tsk(%d) = %d\n",
                  tskid_sender, ercd);
        return ercd;
    }
    if (msg_ok == 0U) {
        tm_putstring((const UB *)"FAIL: message mismatch\n");
        return E_SYS;
    }
    tm_putstring((const UB *)"PASS: message buffer received\n");
    return 0;
}
