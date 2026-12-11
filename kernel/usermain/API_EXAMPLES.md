# micro T-Kernel API examples for SimRV

`usermain1.c` through `usermain13.c` are small, independent application
examples written in the same style as `usermain0.c`.

| Source | Application behavior |
| --- | --- |
| `usermain1.c` | Repeat task sleep and wakeup three times |
| `usermain2.c` | Notify one task with an event flag |
| `usermain3.c` | Set and clear event-flag status bits |
| `usermain4.c` | Notify a waiting task with a semaphore |
| `usermain5.c` | Make a worker wait for a mutex held by another task |
| `usermain6.c` | Transfer text between two tasks |
| `usermain7.c` | Pass a mailbox message between two tasks |
| `usermain8.c` | Run one alarm and cancel another scheduled alarm |
| `usermain9.c` | Start and stop a periodic cyclic handler |
| `usermain10.c` | Atomically count events from a task and a timer handler |
| `usermain11.c` | Increment shared data without acquiring a mutex held by another task |
| `usermain12.c` | Intentionally deadlock two tasks by acquiring two mutexes in opposite orders |
| `usermain13.c` | Call `WaitUsec` three times to observe the support library's Zicntr instructions |

Event flags, semaphores, mutexes, message buffers, and mailboxes are ready for
use as soon as their `tk_cre_*` call succeeds. They do not have a separate
start API. Tasks need `tk_sta_tsk`, alarms need `tk_sta_alm`, and a cyclic
handler without `TA_STA` needs `tk_sta_cyc`.

The micro T-Kernel API name is `tk_del_mtx`; `tk_del_mtax` is a typo.

Examples `usermain1.c` through `usermain11.c` finish their application work
and return 0 from `usermain` after all created tasks have exited. The initial
task retries `tk_del_tsk` while it returns `E_OBJ` (the task is not dormant
yet), yielding with `tk_dly_tsk(1U)` between attempts. Only `E_OK` is accepted
as successful deletion; any other deletion error, or an error from the delay,
is printed and returned instead of being treated as normal completion. A
successful deletion confirms task termination and releases its resources,
but does not by itself verify the results of the task body. `usermain1.c` repeats
its sleep/wakeup sequence three times instead of running forever.

Returning from `usermain` enters the kernel shutdown sequence and prints
`<< SYSTEM SHUTDOWN >>` when system messages are enabled. The RISC-V hardware
shutdown implementation then disables interrupts and halts in a loop; this
does not by itself terminate the host simulator process. Use the simulator's
instruction limit or stop it after observing the shutdown message.

In `usermain11.c`, the holder keeps the mutex locked while sleeping until
the worker finishes. The worker deliberately calls neither `tk_loc_mtx` nor
`tk_ref_mtx` and increments `shared_count` from 0 to 1. The holder confirms
the change before unlocking. A mutex only coordinates tasks that acquire
it; it does not automatically prevent other tasks from accessing a variable.

In `usermain12.c`, the first task (priority 10) locks X and starts the
higher-priority second task (priority 9). The second task immediately runs,
locks Y, and waits for X. The first task then resumes and waits for Y while
still holding X. Both requests use `TMO_FEVR`, so neither task reaches its
unlock calls. After the two "waiting forever" messages, no further
application output is expected. This example intentionally does not finish;
stop the simulator or use a finite instruction limit. No timer delay is
needed to establish the circular wait.

## Build one example

For `usermain13.c`, run `python3 verify_waitusec.py` from `mtkernel-simrv`
to build and check the executed CSR instructions automatically. See
`mtkernel-simrv/WAITUSEC_CHECK.md` for the results and timing limitation.

Run the following from `mtkernel-simrv`, replacing `2` with the desired
example number:

```sh
make -B APP_SOURCE=../mtkernel_cfu/kernel/usermain/usermain2.c all
```

## Run one example

```sh
../SimRV/build/rv32-release/SimRV \
  -b -m build/mtkernel-simrv.elf \
  --misa rv32imac --ia --cli --steps 400000000
```

Examples that contain delays or timer handlers need more simulated
instructions than examples that only call an object API directly. The limit
above allows the three sleep/wakeup rounds in `usermain1.c`, the alarm
sequence in `usermain8.c`, and the counter test in `usermain10.c` to finish.
