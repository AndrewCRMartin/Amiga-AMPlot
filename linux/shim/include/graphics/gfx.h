/* Shim <graphics/gfx.h>: planar bitmaps.
 * MoG builds BitMaps by hand (InitBitMap + AllocRaster + movewords of
 * planar UWORD data) and blits them with BltBitMap(). Plane data is kept
 * in Amiga planar layout: one bit per pixel per plane, rows of
 * BytesPerRow bytes, most significant bit = leftmost pixel. Since MoG
 * copies it as UWORDs (not bytes) the values, not the byte order, carry
 * over; the backend converts plane rows to chunky pixels on blit. */
#ifndef GRAPHICS_GFX_H
#define GRAPHICS_GFX_H
#include <exec/types.h>

typedef UBYTE *PLANEPTR;

struct Rectangle {
   WORD MinX, MinY;
   WORD MaxX, MaxY;
};

struct BitMap {
   UWORD    BytesPerRow;
   UWORD    Rows;
   UBYTE    Flags;
   UBYTE    Depth;
   UWORD    pad;
   PLANEPTR Planes[8];
};

/* Bytes needed for one plane of w x h pixels (rows are word-aligned). */
#define RASSIZE(w,h)  ((ULONG)(h) * (((ULONG)(w) + 15) >> 3 & 0xFFFE))
#endif /* GRAPHICS_GFX_H */
