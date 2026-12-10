/* Shim <graphics/text.h>: font requests. */
#ifndef GRAPHICS_TEXT_H
#define GRAPHICS_TEXT_H
#include <exec/types.h>
#include <exec/ports.h>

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

/* As in the NDK. The shim draws every font with its one built-in 8x8
 * font (shim_fonts.c), so tf_YSize/tf_XSize/tf_Baseline describe that,
 * whatever size was asked for; ln_Name keeps the name asked for. */
struct TextFont {
   struct Message tf_Message;
   UWORD  tf_YSize;
   UBYTE  tf_Style;
   UBYTE  tf_Flags;
   UWORD  tf_XSize;
   UWORD  tf_Baseline;
   UWORD  tf_BoldSmear;
   UWORD  tf_Accessors;
   UBYTE  tf_LoChar;
   UBYTE  tf_HiChar;
   APTR   tf_CharData;
   UWORD  tf_Modulo;
   APTR   tf_CharLoc;
   APTR   tf_CharSpace;
   APTR   tf_CharKern;
};
#endif /* GRAPHICS_TEXT_H */
