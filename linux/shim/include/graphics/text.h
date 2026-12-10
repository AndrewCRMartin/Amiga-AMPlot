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

struct TextAttr {
   STRPTR ta_Name;      /* e.g. "topaz.font" */
   UWORD  ta_YSize;
   UBYTE  ta_Style;
   UBYTE  ta_Flags;
};

struct TextFont;        /* opaque: never dereferenced by MoG */
#endif /* GRAPHICS_TEXT_H */
