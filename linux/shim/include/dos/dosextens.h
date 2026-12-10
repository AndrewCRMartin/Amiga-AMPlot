/* Shim <dos/dosextens.h>.
 *
 * struct FileHandle is deliberately left INCOMPLETE. MoG stores the BPTR
 * returned by Open() in a `struct FileHandle *` and casts it back with
 * Close((BPTR)fh) without ever dereferencing it (see the audit, section 4).
 * In the shim that value is a small handle number (an index into the
 * shim's file table), so the type being incomplete makes the compiler
 * reject any accidental dereference.
 *
 * Small handle numbers are a deliberate 64-bit safety measure: all file
 * and lock BPTRs are below 0x7FFF (asserted in shim_dos.c), so they are
 * never truncated, even where the original code keeps them in a LONG or
 * int (routines/iff.c). */
#ifndef DOS_DOSEXTENS_H
#define DOS_DOSEXTENS_H
#include <dos/dos.h>
#include <exec/tasks.h>
#include <exec/ports.h>
#include <exec/lists.h>

struct FileHandle;

/* The same holds for locks: Lock() returns a small handle number (from
 * 0x4000 up, distinct from file handles), which routines/GetAFile/
 * getfile.c keeps in a `struct FileLock *`. */
struct FileLock;

/*
 * struct Process: an exec Task with DOS's fields after it, in the NDK's
 * order. On the Amiga a program started from the CLI or Workbench is a
 * Process, and code casts FindTask(NULL) to one: routines/GetAFile.c
 * saves, sets and restores pr_WindowPtr around the file requester. The
 * shim's FindTask() therefore allocates every task as a struct Process
 * (shim_exec.c), so those fields are real storage. Only that storage is
 * provided; the shim's DOS does not act on any of them.
 */
struct Process {
   struct Task    pr_Task;
   struct MsgPort pr_MsgPort;      /* DOS packet port                    */
   WORD           pr_Pad;
   BPTR           pr_SegList;
   LONG           pr_StackSize;
   APTR           pr_GlobVec;
   LONG           pr_TaskNum;      /* CLI number, 0 if not a CLI         */
   BPTR           pr_StackBase;
   LONG           pr_Result2;      /* IoErr() value                      */
   BPTR           pr_CurrentDir;
   BPTR           pr_CIS;
   BPTR           pr_COS;
   APTR           pr_ConsoleTask;
   APTR           pr_FileSystemTask;
   BPTR           pr_CLI;
   APTR           pr_ReturnAddr;
   APTR           pr_PktWait;
   APTR           pr_WindowPtr;    /* window for DOS requesters: NULL =
                                      Workbench screen, -1 = none        */
   /* V36 */
   BPTR           pr_HomeDir;
   LONG           pr_Flags;
   void         (*pr_ExitCode)(void);
   LONG           pr_ExitData;
   UBYTE         *pr_Arguments;
   struct MinList pr_LocalVars;
   ULONG          pr_ShellPrivate;
   BPTR           pr_CES;
};
#endif /* DOS_DOSEXTENS_H */
