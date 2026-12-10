/* Shim <iff/ilbm.h>: EA's ILBM definitions (public domain, 1/86), as
 * used by routines/ILBM/ilbmw.c and routines/iff.c. routines/iff.c
 * defines CamgChunk and PutCAMG itself, so they are not here.
 *
 * BitMapHeader is written to disk as a raw native struct (PutBMHD):
 * see the audit, section 4. Functions are declared without prototypes,
 * as in iff/iff.h, to match the K&R definitions in ilbmw.c. */
#ifndef ILBM_H
#define ILBM_H
#include <exec/types.h>
#include <graphics/gfx.h>
#include <iff/iff.h>

#define ID_ILBM  MakeID('I','L','B','M')
#define ID_BMHD  MakeID('B','M','H','D')
#define ID_CMAP  MakeID('C','M','A','P')
#define ID_GRAB  MakeID('G','R','A','B')
#define ID_DEST  MakeID('D','E','S','T')
#define ID_SPRT  MakeID('S','P','R','T')
#define ID_CAMG  MakeID('C','A','M','G')
#define ID_BODY  MakeID('B','O','D','Y')

/* ---------- BitMapHeader ---------- */
typedef UBYTE Masking;
#define mskNone                 0
#define mskHasMask              1
#define mskHasTransparentColor  2
#define mskLasso                3

typedef UBYTE Compression;
#define cmpNone      0
#define cmpByteRun1  1

#define x320x200Aspect 10
#define y320x200Aspect 11
#define x320x400Aspect 20
#define y320x400Aspect 11
#define x640x200Aspect  5
#define y640x200Aspect 11
#define x640x400Aspect 10
#define y640x400Aspect 11

typedef struct {
   UWORD w, h;                /* raster width & height in pixels        */
   WORD  x, y;                /* position for this image                */
   UBYTE nPlanes;             /* # source bitplanes                     */
   Masking masking;
   Compression compression;
   UBYTE pad1;                /* unused; for consistency put 0 here     */
   UWORD transparentColor;    /* transparent "color number"             */
   UBYTE xAspect, yAspect;    /* pixel aspect, a ratio width : height   */
   WORD  pageWidth, pageHeight;  /* source "page" size in pixels        */
} BitMapHeader;

#define RowBytes(w)   (((w) + 15) >> 4 << 1)

/* ---------- ColorRegister ---------- */
typedef struct {
   UBYTE red, green, blue;
} ColorRegister;
#define sizeofColorRegister  3

typedef WORD Color4;          /* Amiga RAM version of a color-register  */

#define MaxAmDepth 6

/* ---------- Point2D (GRAB) ---------- */
typedef struct {
   WORD x, y;
} Point2D;

/* ---------- DestMerge (DEST) ---------- */
typedef struct {
   UBYTE depth;
   UBYTE pad1;
   UWORD planePick;
   UWORD planeOnOff;
   UWORD planeMask;
} DestMerge;

/* ---------- SpritePrecedence (SPRT) ---------- */
typedef UWORD SpritePrecedence;

/* ---------- BODY ---------- */
#define MaxSrcPlanes 16+1

/* ---------- ILBM Writer (routines/ILBM/ilbmw.c) ---------- */
extern IFFP InitBMHdr();
extern IFFP PutCMAP();
extern IFFP PutBODY();

#define PutBMHD(context, bmHdr)  \
    PutCk(context, ID_BMHD, sizeof(BitMapHeader), (BYTE *)bmHdr)

#define PutGRAB(context, point2D)  \
    PutCk(context, ID_GRAB, sizeof(Point2D), (BYTE *)point2D)

#define PutDEST(context, destMerge)  \
    PutCk(context, ID_DEST, sizeof(DestMerge), (BYTE *)destMerge)

#define PutSPRT(context, spritePrec)  \
    PutCk(context, ID_SPRT, sizeof(SpritePrecedence), (BYTE *)spritePrec)

/* ---------- ILBM Reader (ilbmr.c: not part of this source tree) ---------- */
extern IFFP GetCMAP();
extern IFFP GetBODY();

#define GetBMHD(context, bmHdr)  \
    IFFReadBytes(context, (BYTE *)bmHdr, sizeof(BitMapHeader))
#endif /* ILBM_H */
