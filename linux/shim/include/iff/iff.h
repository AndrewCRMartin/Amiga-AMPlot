/* Shim <iff/iff.h>: Electronic Arts' IFF-85 support header (public
 * domain, Jerry Morrison and Steve Shaw, 1/86), as used by
 * routines/ILBM/iffw.c and routines/iff.c. Definitions follow the EA
 * originals.
 *
 * The functions are declared without prototypes, as the EA header did
 * for non-Lattice compilers: their definitions in routines/ILBM/ are
 * K&R-style, and prototypes with narrow (WORD/UBYTE) parameters would not
 * match them.
 *
 * ChunkHeader and the IDs are written to disk with native byte order
 * (iffw.c:48,155,196): see the audit, section 4. */
#ifndef IFF_H
#define IFF_H
#include <exec/types.h>
#include <libraries/dos.h>

typedef LONG IFFP;            /* status code result from an IFF procedure */

#define IFF_OKAY      0L      /* keep going                             */
#define END_MARK     -1L      /* end of a group                         */
#define IFF_DONE     -2L      /* client is done                         */
#define DOS_ERROR    -3L
#define NOT_IFF      -4L      /* not an IFF file                        */
#define NO_FILE      -5L      /* tried to open the file: not found      */
#define CLIENT_ERROR -6L      /* client made an invalid request         */
#define BAD_FORM     -7L      /* a client read procedure complains      */
#define SHORT_CHUNK  -8L      /* client asked for more than the chunk   */
#define BAD_IFF      -9L      /* mal-formed IFF file                    */
#define LAST_ERROR   (IFFP)BAD_IFF

#define CheckIFFP()   { if (iffp != IFF_OKAY) return(iffp); }

typedef LONG ID;              /* four-character IDentifier              */

#define MakeID(a,b,c,d) \
   ( (LONG)(a)<<24L | (LONG)(b)<<16L | (c)<<8 | (d) )

#define FORM    MakeID('F','O','R','M')
#define PROP    MakeID('P','R','O','P')
#define LIST    MakeID('L','I','S','T')
#define CAT     MakeID('C','A','T',' ')
#define FILLER  MakeID(' ',' ',' ',' ')

#define NULL_CHUNK 0L         /* no current chunk                       */

typedef struct {
   ID   ckID;
   LONG ckSize;
} ChunkHeader;

typedef struct {
   ID   ckID;
   LONG ckSize;
   UBYTE ckData[1 /*REALLY: ckSize*/];
} Chunk;

#define szNotYetKnown 0x80000001L   /* size of a chunk not yet known    */

#define IS_ODD(a)      ((a) & 1)
#define WordAlign(size)   ((size+1)&~1)
#define ChunkPSize(dataSize)  (WordAlign(dataSize) + sizeof(ChunkHeader))

typedef struct {
   ID   ckID;
   LONG ckSize;
   ID   grpSubID;
} GroupHeader;

typedef struct {
   ID   ckID;
   LONG ckSize;
   ID   grpSubID;
   UBYTE grpData[1 /*REALLY: ckSize-sizeof(grpSubID)*/];
} GroupChunk;

/* ---------- IFF Reader / Writer contexts ---------- */
typedef struct _ClientFrame {
   IFFP (*getList)(), (*getProp)(), (*getForm)(), (*getCat)();
   /* client's own data follows */
} ClientFrame;

typedef struct _GroupContext {
   struct _GroupContext *parent; /* NULL for the file context           */
   ClientFrame *clientFrame;  /* reader data & client's context state   */
   BPTR file;                 /* byte-stream file handle                */
   LONG position;             /* the context's logical file position    */
   LONG bound;                /* the context's logical end (EOF bound)  */
   ChunkHeader ckHdr;         /* current chunk header                   */
   ID subtype;                /* group's subtype ID when reading        */
   LONG bytesSoFar;           /* # bytes read/written of current chunk  */
} GroupContext;

#define ChunkMoreBytes(gc)  ((gc)->ckHdr.ckSize - (gc)->bytesSoFar)

/* ---------- IFF Reader (iffr.c: not part of this source tree) ---------- */
extern IFFP OpenRIFF();
extern IFFP OpenRGroup();
extern IFFP CloseRGroup();
extern ID   GetChunkHdr();
extern IFFP IFFReadBytes();
extern IFFP SkipGroup();
extern IFFP ReadIFF();
extern IFFP ReadIList();
extern IFFP ReadICat();
extern ID   GetFChunkHdr();
extern ID   GetF1ChunkHdr();
extern ID   GetPChunkHdr();

/* ---------- IFF Writer (routines/ILBM/iffw.c) ---------- */
extern IFFP OpenWIFF();
extern IFFP StartWGroup();
extern IFFP EndWGroup();
extern IFFP OpenWGroup();
extern IFFP CloseWGroup();
extern IFFP PutCk();
extern IFFP PutCkHdr();
extern IFFP IFFWriteBytes();
extern IFFP PutCkEnd();
#endif /* IFF_H */
