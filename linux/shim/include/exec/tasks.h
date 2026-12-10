/* Shim <exec/tasks.h>: tasks and signals.
 *
 * In the shim every POSIX thread that calls exec is an exec Task, created
 * on first use (FindTask(NULL)). Only the leading NDK fields are kept;
 * the scheduling and stack fields have no meaning on Linux. */
#ifndef EXEC_TASKS_H
#define EXEC_TASKS_H
#include <exec/nodes.h>

struct Task {
   struct Node tc_Node;          /* ln_Name: thread name                 */
   UBYTE       tc_Flags;
   UBYTE       tc_State;         /* TS_RUN, or TS_WAIT inside Wait()      */
   BYTE        tc_IDNestCnt;
   BYTE        tc_TDNestCnt;
   ULONG       tc_SigAlloc;      /* allocated signal bits                 */
   ULONG       tc_SigWait;       /* bits being waited for                 */
   ULONG       tc_SigRecvd;      /* bits received                         */
   ULONG       tc_SigExcept;
   APTR        tc_UserData;
   /* remaining fields are private to exec: omitted */
};

/* tc_State */
#define TS_INVALID  0
#define TS_ADDED    1
#define TS_RUN      2
#define TS_READY    3
#define TS_WAIT     4

/* Signals 0-15 are reserved for the system; AllocSignal(-1) hands out
 * 31 downwards. */
#define SIGB_ABORT    0
#define SIGB_CHILD    1
#define SIGB_BLIT     4
#define SIGB_SINGLE   4
#define SIGB_INTUITION 5
#define SIGB_DOS      8
#define SIGF_ABORT    (1L<<0)
#define SIGF_CHILD    (1L<<1)
#define SIGF_BLIT     (1L<<4)
#define SIGF_SINGLE   (1L<<4)
#define SIGF_INTUITION (1L<<5)
#define SIGF_DOS      (1L<<8)
#endif /* EXEC_TASKS_H */
