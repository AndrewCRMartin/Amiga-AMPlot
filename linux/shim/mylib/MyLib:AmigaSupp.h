/* "MyLib:AmigaSupp.h" -> routines/AmigaSupp.h (the original library header).
 * The original headers have no include guards; this wrapper adds one,
 * shared by every alias of the same header. */
#ifndef SHIM_REAL_AMIGASUPP_H
#define SHIM_REAL_AMIGASUPP_H
#include <graphics/gfxbase.h>
#include <intuition/intuition.h>

/*
 * 64-bit fix: AmigaSupp.h declares InitDBuff() K&R-style with no return
 * type, so callers would treat the struct RastPort * it returns as a
 * 32-bit int and truncate it (current/main.c:532). Rename that one
 * declaration out of the way and declare the real signature instead.
 * The implementation is linux/shim/src/moglib_dbuff.c, because
 * routines/DBuff.c itself ends with return((int)rport2).
 */
#define InitDBuff InitDBuff_KR_decl_from_AmigaSupp_h
#include "../../../routines/AmigaSupp.h"
#undef  InitDBuff
struct RastPort *InitDBuff(struct GfxBase *GfxBase, struct Screen *screen,
                           int depth, struct Window *window);
#endif
