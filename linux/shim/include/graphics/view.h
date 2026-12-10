/* Shim <graphics/view.h>: viewports, colour maps and display modes. */
#ifndef GRAPHICS_VIEW_H
#define GRAPHICS_VIEW_H
#include <graphics/gfx.h>

/* ViewPort / NewScreen ViewModes */
#define GENLOCK_VIDEO    0x0002
#define LACE             0x0004
#define SUPERHIRES       0x0020
#define PFBA             0x0040
#define EXTRA_HALFBRITE  0x0080
#define GENLOCK_AUDIO    0x0100
#define DUALPF           0x0400
#define HAM              0x0800
#define EXTENDED_MODE    0x1000
#define VP_HIDE          0x2000
#define SPRITES          0x4000
#define HIRES            0x8000
#define LORES            0x0000

/* Colour table, as in V39: Count entries of 12-bit 0x0RGB holding the
 * high 4 bits of each gun (GetRGB4()/SetRGB4()/LoadRGB4()), and, for
 * 8 bits per gun (SetRGB32()/LoadRGB32()/GetRGB32()), LowColorBits with
 * the low 4 bits in the same 0x0RGB layout. A ColorMap with no
 * LowColorBits has 12-bit colours (each nibble is doubled: 0xF -> 0xFF). */
struct ColorMap {
   UBYTE Flags;
   UBYTE Type;          /* COLORMAP_TYPE_V39 when LowColorBits is used */
   UWORD Count;
   APTR  ColorTable;    /* UWORD[Count]: high nibbles, 0x0RGB          */
   APTR  cm_vpe;        /* private                                      */
   APTR  LowColorBits;  /* UWORD[Count]: low nibbles, 0x0RGB, or NULL   */
   /* further V39 fields omitted: not used here */
};
#define COLORMAP_TYPE_V1_2 0x00
#define COLORMAP_TYPE_V1_4 0x01
#define COLORMAP_TYPE_V36  COLORMAP_TYPE_V1_4
#define COLORMAP_TYPE_V39  0x02

struct CopList;         /* opaque */
struct UCopList;
struct cprlist;

/* Playfield description hanging off a ViewPort. Double buffering
 * (routines/DBuff.c) works by switching RasInfo->BitMap. */
struct RasInfo {
   struct RasInfo *Next;
   struct BitMap  *BitMap;
   WORD            RxOffset, RyOffset;
};

struct ViewPort {
   struct ViewPort *Next;
   struct ColorMap *ColorMap;   /* MoG: GetRGB4(vp->ColorMap, pen) */
   struct CopList  *DspIns;
   struct CopList  *SprIns;
   struct CopList  *ClrIns;
   struct UCopList *UCopIns;
   WORD             DWidth, DHeight;
   WORD             DxOffset, DyOffset;
   UWORD            Modes;
   UBYTE            SpritePriorities;
   UBYTE            ExtendedModes;
   struct RasInfo  *RasInfo;
};

struct View {
   struct ViewPort *ViewPort;
   struct cprlist  *LOFCprList;
   struct cprlist  *SHFCprList;
   WORD             DyOffset, DxOffset;
   UWORD            Modes;
};
#endif /* GRAPHICS_VIEW_H */
