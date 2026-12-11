/* Shim <clib/exec_protos.h>: exec.library, NDK signatures.
 * Implemented in linux/shim/src/shim_exec.c on POSIX threads. */
#ifndef CLIB_EXEC_PROTOS_H
#define CLIB_EXEC_PROTOS_H
#include <exec/exec.h>

/* Libraries */
struct Library *OpenLibrary(CONST_STRPTR libName, ULONG version);
void            CloseLibrary(struct Library *library);

/* Memory */
APTR            AllocMem(ULONG byteSize, ULONG requirements);
void            FreeMem(APTR memoryBlock, ULONG byteSize);
APTR            AllocVec(ULONG byteSize, ULONG requirements);
void            FreeVec(APTR memoryBlock);
ULONG           AvailMem(ULONG requirements);

/* Lists (NewList is amiga.lib on the Amiga) */
void            NewList(struct List *list);
void            Insert(struct List *list, struct Node *node,
                       struct Node *pred);
void            AddHead(struct List *list, struct Node *node);
void            AddTail(struct List *list, struct Node *node);
void            Remove(struct Node *node);
struct Node    *RemHead(struct List *list);
struct Node    *RemTail(struct List *list);
void            Enqueue(struct List *list, struct Node *node);
struct Node    *FindName(struct List *list, CONST_STRPTR name);

/* Tasks and signals */
struct Task    *FindTask(CONST_STRPTR name);
BYTE            AllocSignal(LONG signalNum);
void            FreeSignal(LONG signalNum);
ULONG           SetSignal(ULONG newSignals, ULONG signalSet);
void            Signal(struct Task *task, ULONG signalSet);
ULONG           Wait(ULONG signalSet);
void            Forbid(void);
void            Permit(void);

/* Message ports */
struct MsgPort *CreateMsgPort(void);
void            DeleteMsgPort(struct MsgPort *port);
void            PutMsg(struct MsgPort *port, struct Message *message);
struct Message *GetMsg(struct MsgPort *port);
void            ReplyMsg(struct Message *message);
struct Message *WaitPort(struct MsgPort *port);

/* Devices (timer.device only: see <devices/timer.h>) */
BYTE            OpenDevice(CONST_STRPTR devName, ULONG unitNumber,
                           struct IORequest *ioRequest, ULONG flags);
void            CloseDevice(struct IORequest *ioRequest);
BYTE            DoIO(struct IORequest *ioRequest);
void            SendIO(struct IORequest *ioRequest);
struct IORequest *CheckIO(struct IORequest *ioRequest);
BYTE            WaitIO(struct IORequest *ioRequest);
LONG            AbortIO(struct IORequest *ioRequest);
APTR            CreateIORequest(struct MsgPort *port, ULONG size);
void            DeleteIORequest(APTR iorequest);

/* amiga.lib */
void            BeginIO(struct IORequest *ioRequest);
struct IORequest *CreateExtIO(struct MsgPort *port, LONG ioSize);
void            DeleteExtIO(struct IORequest *ioExt);
struct IOStdReq *CreateStdIO(struct MsgPort *port);
void            DeleteStdIO(struct IOStdReq *ioReq);
struct MsgPort *CreatePort(CONST_STRPTR name, LONG pri);
void            DeletePort(struct MsgPort *port);

/* Public ports: a named port from CreatePort() is public, as amiga.lib
 * made it, so ARexx macros (shim_rexx.c) can find it by name. */
void            AddPort(struct MsgPort *port);
void            RemPort(struct MsgPort *port);
struct MsgPort *FindPort(CONST_STRPTR name);
#endif
