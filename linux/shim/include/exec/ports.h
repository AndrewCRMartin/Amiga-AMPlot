/* Shim <exec/ports.h>: message ports and messages.
 * MoG uses: Window->UserPort->mp_SigBit, and GetMsg()/ReplyMsg() on
 * struct IntuiMessage, which starts with an embedded struct Message. */
#ifndef EXEC_PORTS_H
#define EXEC_PORTS_H
#include <exec/lists.h>

struct MsgPort {
   struct Node  mp_Node;
   UBYTE        mp_Flags;
   UBYTE        mp_SigBit;     /* signal bit number; Wait(1 << mp_SigBit) */
   void        *mp_SigTask;    /* struct Task * to signal              */
   struct List  mp_MsgList;
};

struct Message {
   struct Node     mn_Node;
   struct MsgPort *mn_ReplyPort;
   UWORD           mn_Length;
};

/* mp_Flags: what PutMsg() does on arrival */
#define PF_ACTION    3
#define PA_SIGNAL    0        /* Signal(mp_SigTask, 1 << mp_SigBit)      */
#define PA_SOFTINT   1        /* not supported by the shim: ignored      */
#define PA_IGNORE    2

#define IsMsgPortEmpty(x) \
   (((x)->mp_MsgList.lh_TailPred) == (struct Node *)(&(x)->mp_MsgList))
#endif /* EXEC_PORTS_H */
