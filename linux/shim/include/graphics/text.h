/* Shim <graphics/text.h>: font requests. */
#ifndef GRAPHICS_TEXT_H
#define GRAPHICS_TEXT_H
#include <exec/types.h>

#define FS_NORMAL       0
#define FSF_UNDERLINED  (1<<0)
#define FSF_BOLD        (1<<1)
#define FSF_ITALIC      (1<<2)
#define FPF_ROMFONT     (1<<0)
#define FPF_DISKFONT    (1<<1)
#define FPF_REVPATH     (1<<2)
#define FPF_TALLDOT     (1<<3)
#define FPF_WIDEDOT     (1<<4)
#define FPF_PROPORTIONAL (1<<5)
#define FPF_DESIGNED    (1<<6)
#define FPF_REMOVED     (1<<7)  /* current/fonts.c skips these fonts */

struct TextAttr {
   STRPTR ta_Name;      /* e.g. "topaz.font" */
   UWORD  ta_YSize;
   UBYTE  ta_Style;
   UBYTE  ta_Flags;
};

struct TextFont;        /* opaque: never dereferenced by MoG */
#endif /* GRAPHICS_TEXT_H */
