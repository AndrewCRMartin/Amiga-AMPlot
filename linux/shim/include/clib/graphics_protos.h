/* Shim <clib/graphics_protos.h>: graphics.library functions used by the
 * MoG tools. Colours are 12-bit 0x0RGB; r, g, b arguments are 0-15. */
#ifndef CLIB_GRAPHICS_PROTOS_H
#define CLIB_GRAPHICS_PROTOS_H
#include <graphics/gfx.h>
#include <graphics/rastport.h>
#include <graphics/view.h>

/* Pens and drawing */
void SetAPen(struct RastPort *rp, ULONG pen);
void SetBPen(struct RastPort *rp, ULONG pen);
void SetDrMd(struct RastPort *rp, ULONG drawMode);
void Move(struct RastPort *rp, LONG x, LONG y);
void Draw(struct RastPort *rp, LONG x, LONG y);
LONG Text(struct RastPort *rp, CONST_STRPTR string, ULONG count);
WORD TextLength(struct RastPort *rp, CONST_STRPTR string, ULONG count);
LONG WritePixel(struct RastPort *rp, LONG x, LONG y);  /* 0, or -1: outside */
LONG ReadPixel(struct RastPort *rp, LONG x, LONG y);   /* pen, or -1       */
void RectFill(struct RastPort *rp, LONG xMin, LONG yMin,
              LONG xMax, LONG yMax);

/* Area fills (see shim_graphics.c): solid, even-odd */
void  InitArea(struct AreaInfo *areaInfo, APTR vectorBuffer, LONG maxVectors);
struct TmpRas *InitTmpRas(struct TmpRas *tmpRas, PLANEPTR buffer, LONG size);
LONG  AreaMove(struct RastPort *rp, LONG x, LONG y);
LONG  AreaDraw(struct RastPort *rp, LONG x, LONG y);
LONG  AreaEllipse(struct RastPort *rp, LONG xCenter, LONG yCenter,
                  LONG a, LONG b);
LONG  AreaEnd(struct RastPort *rp);

/* Colour */
void  SetRGB4(struct ViewPort *vp, LONG index, ULONG red, ULONG green,
              ULONG blue);
ULONG GetRGB4(struct ColorMap *colorMap, LONG entry);
void  LoadRGB4(struct ViewPort *vp, UWORD *colors, LONG count);
/* 32 bits per gun, left-justified (0xFFFFFFFF = full); 8 are kept. */
void  SetRGB32(struct ViewPort *vp, ULONG n, ULONG r, ULONG g, ULONG b);
/* table: {(count << 16) | first, count * {r, g, b}}..., then 0 */
void  LoadRGB32(struct ViewPort *vp, ULONG *table);
void  GetRGB32(struct ColorMap *cm, ULONG firstcolor, ULONG ncolors,
               ULONG *table);

/* Rastports and display */
void InitRastPort(struct RastPort *rp);
void SetRast(struct RastPort *rp, ULONG pen);
LONG MrgCop(struct View *view);

/* Bitmaps */
void     InitBitMap(struct BitMap *bitMap, LONG depth, LONG width,
                    LONG height);
PLANEPTR AllocRaster(ULONG width, ULONG height);
void     FreeRaster(PLANEPTR p, ULONG width, ULONG height);
LONG     BltBitMap(struct BitMap *srcBitMap, LONG xSrc, LONG ySrc,
                   struct BitMap *destBitMap, LONG xDest, LONG yDest,
                   LONG xSize, LONG ySize, ULONG minterm, ULONG mask,
                   PLANEPTR tempA);
/* Blit into a RastPort: through its layer (offset, clipping, windows in
 * front) and its Mask, with the same minterms as BltBitMap(). */
void     BltBitMapRastPort(struct BitMap *srcBitMap, LONG xSrc, LONG ySrc,
                           struct RastPort *destRP, LONG xDest, LONG yDest,
                           LONG xSize, LONG ySize, ULONG minterm);

/* Fonts (current/fonts.c, routines/font.c). Declared so every call has
 * a prototype; not yet implemented by the shim. */
struct TextAttr;
struct TextFont *OpenFont(struct TextAttr *textAttr);
LONG     SetFont(struct RastPort *rp, struct TextFont *textFont);
void     CloseFont(struct TextFont *textFont);
#endif
