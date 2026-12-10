/* "DBuff.p": the prototype file SAS/C generated from routines/DBuff.c
 * (lc -pr); generated files were not kept in the repository. These are
 * the prototypes it would contain. */
#ifndef SHIM_DBUFF_P
#define SHIM_DBUFF_P
#include <exec/types.h>
#include <intuition/intuition.h>
#include <graphics/gfxbase.h>

struct RastPort *InitDBuff(struct GfxBase *GfxBase, struct Screen *screen,
                           int depth, struct Window *window);
int SetView1(void);
int SetView2(void);
int SwapView(struct Screen *scrn);
int FreeDBuff(struct Screen *screen, int depth, struct RastPort *rport2);

#ifdef DEMO
struct Screen *make_screen(SHORT y, SHORT w, SHORT h, SHORT d, UBYTE colour0,
                UBYTE colour1, USHORT mode, UBYTE *name);
struct Window *make_window(SHORT x, SHORT y, SHORT w, SHORT h, UBYTE *name,
                ULONG flags, ULONG iflags, UBYTE colour0, UBYTE colour1,
                struct Screen *screen, struct Gadget *gadg);
int DrawFigure(struct RastPort *rp, int n, int p);
#endif
#endif
