/* Shim <rexx/storage.h>: ARexx message and argstring structures, with
 * the NDK's field order and constants.
 *
 * LP64 change: rm_Result2 is a LONG in the NDK, but when RXFF_RESULT is
 * set it carries a pointer to the result argstring, and the sources read
 * it as one (routines/Rexx/rxil_shell.c:460-462,
 * routines/Rexx/rxil_fix/handle_return.c:137-143). Here it is an
 * intptr_t, so the pointer survives on a 64-bit host; error codes
 * (ERR10_xxx) still fit.
 *
 * The rexxsyslib.library prototypes are not declared here: rxil.h
 * declares its own (CreateRexxMsg, CreateArgstring, ...), and a second
 * set with NDK types would conflict with it. */
#ifndef REXX_STORAGE_H
#define REXX_STORAGE_H
#include <exec/types.h>
#include <exec/nodes.h>
#include <exec/lists.h>
#include <exec/ports.h>
#include <exec/libraries.h>

/* An argstring: a pointer to ra_Buff is what ARexx passes around. */
struct RexxArg {
   LONG   ra_Size;            /* allocated length                       */
   UWORD  ra_Length;          /* length of the string                   */
   UBYTE  ra_Flags;
   UBYTE  ra_Hash;
   BYTE   ra_Buff[8];         /* the string; really ra_Length+1 bytes   */
};

#define MAXRMARG  15          /* maximum arguments                      */

struct RexxMsg {
   struct Message rm_Node;
   APTR      rm_TaskBlock;    /* global structure (private)             */
   APTR      rm_LibBase;      /* library base (private)                 */
   LONG      rm_Action;       /* command (action) code                  */
   LONG      rm_Result1;      /* primary result (return code)           */
   intptr_t  rm_Result2;      /* secondary result: NDK LONG, see above  */
   STRPTR    rm_Args[16];     /* argument block (ARG0-ARG15)            */

   struct MsgPort *rm_PassPort; /* forwarding port                      */
   STRPTR    rm_CommAddr;     /* host address (port name)               */
   STRPTR    rm_FileExt;      /* file extension                         */
   BPTR      rm_Stdin;        /* input stream (filehandle)              */
   BPTR      rm_Stdout;       /* output stream (filehandle)             */
   LONG      rm_avail;        /* future expansion                       */
};

/* Field definitions */
#define ARG0(rmp) ((rmp)->rm_Args[0])
#define ARG1(rmp) ((rmp)->rm_Args[1])
#define ARG2(rmp) ((rmp)->rm_Args[2])

#define ACTION(rmp) ((rmp)->rm_Action)
#define RESULT1(rmp) ((rmp)->rm_Result1)
#define RESULT2(rmp) ((rmp)->rm_Result2)

/* Command (action) codes for message packets */
#define RXCOMM     0x01000000L
#define RXFUNC     0x02000000L
#define RXCLOSE    0x03000000L
#define RXQUERY    0x04000000L
#define RXADDFH    0x07000000L
#define RXADDLIB   0x08000000L
#define RXREMLIB   0x09000000L
#define RXADDCON   0x0A000000L
#define RXREMCON   0x0B000000L
#define RXTCOPN    0x0C000000L
#define RXTCCLS    0x0D000000L

/* Command modifier flag bits */
#define RXFB_NOIO     16
#define RXFB_RESULT   17
#define RXFB_STRING   18
#define RXFB_TOKEN    19
#define RXFB_NONRET   20

#define RXFF_NOIO     (1L<<RXFB_NOIO)
#define RXFF_RESULT   (1L<<RXFB_RESULT)
#define RXFF_STRING   (1L<<RXFB_STRING)
#define RXFF_TOKEN    (1L<<RXFB_TOKEN)
#define RXFF_NONRET   (1L<<RXFB_NONRET)

#define RXCODEMASK    0xFF000000L
#define RXARGMASK     0x0000000FL

/* Resource-list node (private to ARexx; here only for completeness) */
struct RexxRsrc {
   struct Node rr_Node;
   WORD   rr_Func;
   APTR   rr_Base;
   LONG   rr_Size;
   LONG   rr_Arg1;
   LONG   rr_Arg2;
};

#define RRT_ANY   0
#define RRT_LIB   1
#define RRT_PORT  2
#define RRT_FILE  3
#define RRT_HOST  4
#define RRT_CLIP  5

#define GLOBALSZ  200
#endif /* REXX_STORAGE_H */
