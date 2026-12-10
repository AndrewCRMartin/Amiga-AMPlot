/* Shim <graphics/rastport.h>: drawing context. */
#ifndef GRAPHICS_RASTPORT_H
#define GRAPHICS_RASTPORT_H
#include <graphics/gfx.h>
#include <graphics/text.h>

/* Draw modes for SetDrMd() and IntuiText/Border DrawMode */
#define JAM1        0
#define JAM2        1
#define COMPLEMENT  2
#define INVERSVID   4

struct Layer;           /* opaque */
struct GelsInfo;

/* Area fills: AreaMove/AreaDraw/AreaEllipse collect a polygon in the
 * AreaInfo's buffer, AreaEnd fills it. On the Amiga the fill is drawn
 * through the TmpRas; the shim fills directly, but still requires one,
 * as the Amiga does. */
struct AreaInfo {
   WORD  *VctrTbl;      /* the vertices, x and y               */
   WORD  *VctrPtr;      /* the next free one                   */
   BYTE  *FlagTbl;      /* per vertex: AREA_MOVE/DRAW/ELLIPSE   */
   BYTE  *FlagPtr;
   WORD   Count;        /* vertices in the table               */
   WORD   MaxCount;     /* the table's size, in vertices       */
   WORD   FirstX, FirstY;
};

struct TmpRas {
   BYTE  *RasPtr;
   LONG   Size;
};

struct RastPort {
   struct Layer    *Layer;
   struct BitMap   *BitMap;     /* MoG reads rp->BitMap for BltBitMap */
   UWORD           *AreaPtrn;
   struct TmpRas   *TmpRas;
   struct AreaInfo *AreaInfo;
   struct GelsInfo *GelsInfo;
   UBYTE            Mask;
   BYTE             FgPen;      /* set by SetAPen() */
   BYTE             BgPen;      /* set by SetBPen() */
   BYTE             AOlPen;
   BYTE             DrawMode;   /* set by SetDrMd() */
   BYTE             AreaPtSz;
   BYTE             linpatcnt;
   BYTE             dummy;
   UWORD            Flags;
   UWORD            LinePtrn;
   WORD             cp_x, cp_y; /* pen position, set by Move()/Draw() */
   UBYTE            minterms[8];
   WORD             PenWidth;
   WORD             PenHeight;
   struct TextFont *Font;
   UBYTE            AlgoStyle;
   UBYTE            TxFlags;
   UWORD            TxHeight;
   UWORD            TxWidth;
   UWORD            TxBaseline;
   WORD             TxSpacing;
   APTR            *RP_User;
   ULONG            longreserved[2];
   UWORD            wordreserved[7];
   UBYTE            reserved[8];
};
#endif /* GRAPHICS_RASTPORT_H */
