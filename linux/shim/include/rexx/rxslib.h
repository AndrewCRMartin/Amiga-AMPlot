/* Shim <rexx/rxslib.h>: the rexxsyslib.library base. Rxil opens it as
 * struct RxsLib * (routines/Rexx/rxil_fix/init.c:132) and only casts it
 * to struct Library *, so only the leading struct Library matters. */
#ifndef REXX_RXSLIB_H
#define REXX_RXSLIB_H
#include <exec/types.h>
#include <exec/libraries.h>
#include <rexx/storage.h>

#define RXSNAME  "rexxsyslib.library"
#define RXSDIR   "REXX"
#define RXSTNAME "ARexx"

struct RxsLib {
   struct Library rl_Node;
   UBYTE  rl_Flags;
   UBYTE  rl_Shadow;
   APTR   rl_SysBase;
   APTR   rl_DOSBase;
   APTR   rl_IeeeDPBase;
   LONG   rl_SegList;
   LONG   rl_NIL;
   LONG   rl_Chunk;
   LONG   rl_MaxNest;
   APTR   rl_NULL;
   APTR   rl_FALSE;
   APTR   rl_TRUE;
   APTR   rl_REXX;
   APTR   rl_COMMAND;
   APTR   rl_STDIN;
   APTR   rl_STDOUT;
   APTR   rl_STDERR;
   STRPTR rl_Version;
   STRPTR rl_TaskName;
   LONG   rl_TaskPri;
   LONG   rl_TaskSeg;
   LONG   rl_StackSize;
   STRPTR rl_RexxDir;
   STRPTR rl_CTABLE;
   STRPTR rl_Notice;
   struct MsgPort rl_RexxPort;
   UWORD  rl_ReadLock;
   LONG   rl_TraceFH;
   struct List rl_TaskList;
   WORD   rl_NumTask;
   struct List rl_LibList;
   WORD   rl_NumLib;
   struct List rl_ClipList;
   WORD   rl_NumClip;
   struct List rl_MsgList;
   WORD   rl_NumMsg;
   struct List rl_PgmList;
   WORD   rl_NumPgm;
   UWORD  rl_TraceCnt;
   WORD   rl_avail;
};
#endif /* REXX_RXSLIB_H */
