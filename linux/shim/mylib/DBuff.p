/* "DBuff.p": the prototype file SAS/C generated from routines/DBuff.c
 * (lc -pr); generated files were not kept in the repository. These are
 * the prototypes it would contain: DBuff.c's functions have no return
 * type, so they return int.
 *
 * InitDBuff() really returns a struct RastPort * squeezed into that int
 * (DBuff.c:190, return((int)rport2)), which truncates it on a 64-bit
 * host. AMPlot does not use DBuff; the mylib:AmigaSupp.h alias declares
 * the pointer-returning signature for code that does, and DBuff.c itself
 * must not be compiled into such a program. */
#ifndef SHIM_DBUFF_P
#define SHIM_DBUFF_P
#include <exec/types.h>
#include <intuition/intuition.h>
#include <graphics/gfxbase.h>

int InitDBuff(struct GfxBase *GfxBase, struct Screen *screen, int depth,
              struct Window *window);
int SetView1(void);
int SetView2(void);
int SwapView(struct Screen *scrn);
int FreeDBuff(struct Screen *screen, int depth, struct RastPort *rport2);

#ifdef DEMO
int make_screen(SHORT y, SHORT w, SHORT h, SHORT d, UBYTE colour0,
                UBYTE colour1, USHORT mode, UBYTE *name);
int make_window(SHORT x, SHORT y, SHORT w, SHORT h, UBYTE *name,
                ULONG flags, ULONG iflags, UBYTE colour0, UBYTE colour1,
                struct Screen *screen, struct Gadget *gadg);
int DrawFigure(struct RastPort *rp, int n, int p);
#endif
#endif
