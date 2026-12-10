/* Shim <graphics/gfxmacros.h>: the RastPort macros. Patterns and the
 * outline pen are stored but not drawn: area fills are solid, without
 * an outline. */
#ifndef GRAPHICS_GFXMACROS_H
#define GRAPHICS_GFXMACROS_H
#include <graphics/rastport.h>

#define AREAOUTLINE 0x08     /* RastPort Flags */

#define SetDrPt(w, p)    ((w)->LinePtrn = (UWORD)(p), (w)->linpatcnt = 15)
#define SetAfPt(w, p, n) ((w)->AreaPtrn = (p), (w)->AreaPtSz = (BYTE)(n))
#define SetOPen(w, c)    ((w)->AOlPen = (BYTE)(c), (w)->Flags |= AREAOUTLINE)
#define SetWrMsk(w, m)   ((w)->Mask = (UBYTE)(m))
#define BNDRYOFF(w)      ((w)->Flags &= (UWORD)~AREAOUTLINE)
#define SetWriteMask(w, m) SetWrMsk(w, m)
#define AreaCircle(rp, cx, cy, r) AreaEllipse(rp, cx, cy, r, r)
#endif
