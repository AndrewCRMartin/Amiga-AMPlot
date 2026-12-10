/* Shim <libraries/iffparse.h>: iffparse.library (V36+) structures and
 * constants, with the NDK's values. Used by current/dr2d.c and
 * current/iffutil.c to write IFF DR2D files.
 *
 * LP64 change: iff_Stream is a ULONG in the NDK, but current/iffutil.c
 * stores the result of Open() in it (iff->iff_Stream = (BPTR)Open(...)),
 * and shim BPTRs are host handles, so here it is a BPTR (intptr_t).
 *
 * The chunk data the sources write is still their raw, native-endian
 * structs (see the audit, section 4); nothing here changes that. */
#ifndef LIBRARIES_IFFPARSE_H
#define LIBRARIES_IFFPARSE_H
#include <exec/types.h>
#include <exec/lists.h>
#include <exec/nodes.h>

struct Hook;                  /* utility/hooks.h: not provided          */
struct ClipboardHandle;       /* clipboard I/O: not provided            */

struct IFFHandle {
   BPTR   iff_Stream;         /* NDK: ULONG (see above)                 */
   ULONG  iff_Flags;
   LONG   iff_Depth;          /* depth of the context stack             */
};

/* iff_Flags */
#define IFFF_READ        0L
#define IFFF_WRITE       1L
#define IFFF_RWBITS      (IFFF_READ | IFFF_WRITE)
#define IFFF_FSEEK       (1L<<1)
#define IFFF_RSEEK       (1L<<2)
#define IFFF_RESERVED    0xFFFF0000L

struct IFFStreamCmd {
   LONG   sc_Command;
   APTR   sc_Buf;
   LONG   sc_NBytes;
};

struct ContextNode {
   struct MinNode cn_Node;
   LONG   cn_ID;
   LONG   cn_Type;
   LONG   cn_Size;
   LONG   cn_Scan;
};

struct LocalContextItem {
   struct MinNode lci_Node;
   ULONG  lci_ID, lci_Type, lci_Ident;
};

struct StoredProperty {
   LONG   sp_Size;
   APTR   sp_Data;
};

struct CollectionItem {
   struct CollectionItem *ci_Next;
   LONG   ci_Size;
   APTR   ci_Data;
};

/* Errors */
#define IFFERR_EOF        -1L
#define IFFERR_EOC        -2L
#define IFFERR_NOSCOPE    -3L
#define IFFERR_NOMEM      -4L
#define IFFERR_READ       -5L
#define IFFERR_WRITE      -6L
#define IFFERR_SEEK       -7L
#define IFFERR_MANGLED    -8L
#define IFFERR_SYNTAX     -9L
#define IFFERR_NOTIFF    -10L
#define IFFERR_NOHOOK    -11L
#define IFF_RETURN2CLIENT -12L

#define MAKE_ID(a,b,c,d) \
   ((ULONG)(a)<<24 | (ULONG)(b)<<16 | (ULONG)(c)<<8 | (ULONG)(d))

#define ID_FORM          MAKE_ID('F','O','R','M')
#define ID_LIST          MAKE_ID('L','I','S','T')
#define ID_CAT           MAKE_ID('C','A','T',' ')
#define ID_PROP          MAKE_ID('P','R','O','P')
#define ID_NULL          MAKE_ID(' ',' ',' ',' ')

#define IFFLCI_PROP         MAKE_ID('p','r','o','p')
#define IFFLCI_COLLECTION   MAKE_ID('c','o','l','l')
#define IFFLCI_ENTRYHANDLER MAKE_ID('e','n','h','d')
#define IFFLCI_EXITHANDLER  MAKE_ID('e','x','h','d')

/* ParseIFF() control */
#define IFFPARSE_SCAN    0L
#define IFFPARSE_STEP    1L
#define IFFPARSE_RAWSTEP 2L

/* StoreLocalItem() positions */
#define IFFSLI_ROOT      1L
#define IFFSLI_TOP       2L
#define IFFSLI_PROP      3L

#define IFFSIZE_UNKNOWN  -1L

/* Stream hook commands */
#define IFFCMD_INIT      0
#define IFFCMD_CLEANUP   1
#define IFFCMD_READ      2
#define IFFCMD_WRITE     3
#define IFFCMD_SEEK      4
#define IFFCMD_ENTRY     5
#define IFFCMD_EXIT      6
#define IFFCMD_PURGELCI  7

#define IFFSCC_INIT      IFFCMD_INIT
#define IFFSCC_CLEANUP   IFFCMD_CLEANUP
#define IFFSCC_READ      IFFCMD_READ
#define IFFSCC_WRITE     IFFCMD_WRITE
#define IFFSCC_SEEK      IFFCMD_SEEK
#endif /* LIBRARIES_IFFPARSE_H */
