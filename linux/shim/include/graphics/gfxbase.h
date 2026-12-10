/* Shim <graphics/gfxbase.h>. MoG only opens/closes graphics.library;
 * routines/DBuff.c reads ActiView and routines/disptype.c reads
 * DisplayFlags. On the Amiga many private fields sit between the two;
 * they are omitted (nothing initialises GfxBase by position). */
#ifndef GRAPHICS_GFXBASE_H
#define GRAPHICS_GFXBASE_H
#include <exec/libraries.h>
#include <graphics/view.h>

struct GfxBase {
   struct Library LibNode;
   struct View   *ActiView;
   UWORD          DisplayFlags;   /* NTSC / GENLOC / PAL bits below */
   /* remaining fields are private to graphics.library: omitted */
};

/* GfxBase->DisplayFlags */
#define NTSC       1
#define GENLOC     2
#define PAL        4
#define TODA_SAFE  8
#endif /* GRAPHICS_GFXBASE_H */
