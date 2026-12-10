/* Fonts: graphics.library OpenFont/SetFont/CloseFont and diskfont.library
 * OpenDiskFont/AvailFonts.
 *
 * The shim draws text with one built-in 8x8 font (shim_graphics.c), so
 * there is one real typeface. Opening any font by any name succeeds, so
 * the program does not fail for want of a font (AMPlot insists on
 * "Times.font", current/fonts.c), and gives the built-in font scaled to
 * the size asked for (ta_YSize), as 2.0's diskfont.library scales a
 * bitmap font it has no designed size of: tf_YSize is that size,
 * tf_XSize the same (the font's cells are square), tf_Baseline scaled
 * to match. SetFont() puts the size in the RastPort, and Text() and
 * TextLength() draw and measure in it. Only size 8 is FPF_DESIGNED.
 *
 * Intuition's own text (menus, gadgets, requesters, IntuiTexts) is
 * always drawn 8x8: IntuiText's ITextFont is not looked at.
 *
 * The name asked for is kept in tf_Message.mn_Node.ln_Name. AvailFonts()
 * lists the one font, as "topaz.font" 8, in memory. */
#include <stdlib.h>
#include <string.h>
#include <proto/graphics.h>
#include <proto/diskfont.h>
#include "shim_internal.h"

#define SHIM_FONT_NAME "topaz.font"
#define SHIM_FONT_MAX  255             /* tallest size given            */

struct TextFont *OpenFont(struct TextAttr *textAttr)
{
   struct TextFont *tf;
   const char *name = textAttr && textAttr->ta_Name ?
                      (const char *)textAttr->ta_Name : SHIM_FONT_NAME;
   int size = textAttr ? textAttr->ta_YSize : 0;

   /* 0 (or nonsense) means the default size */
   if(size <= 0)            size = SHIM_FONT_H;
   if(size > SHIM_FONT_MAX) size = SHIM_FONT_MAX;

   if(!(tf = calloc(1, sizeof(*tf)))) return(NULL);
   if(!(tf->tf_Message.mn_Node.ln_Name = strdup(name)))
   {
      free(tf);
      return(NULL);
   }
   tf->tf_Message.mn_Node.ln_Type = NT_FONT;
   tf->tf_Message.mn_Length = sizeof(*tf);
   tf->tf_YSize     = (UWORD)size;
   tf->tf_XSize     = (UWORD)((size * SHIM_FONT_W + SHIM_FONT_H / 2) /
                              SHIM_FONT_H);
   tf->tf_Baseline  = (UWORD)shim_font_baseline(size);
   tf->tf_Style     = FS_NORMAL;
   tf->tf_Flags     = FPF_ROMFONT;
   if(size == SHIM_FONT_H) tf->tf_Flags |= FPF_DESIGNED;
   tf->tf_BoldSmear = 1;
   tf->tf_Accessors = 1;
   tf->tf_LoChar    = 0;
   tf->tf_HiChar    = 255;
   return(tf);
}

struct TextFont *OpenDiskFont(struct TextAttr *textAttr)
{
   return(OpenFont(textAttr));
}

void CloseFont(struct TextFont *textFont)
{
   if(!textFont) return;
   if(textFont->tf_Accessors > 1) { textFont->tf_Accessors--; return; }
   free(textFont->tf_Message.mn_Node.ln_Name);
   free(textFont);
}

/* The RastPort takes the font's size, which Text() draws in */
LONG SetFont(struct RastPort *rp, struct TextFont *textFont)
{
   if(!rp || !textFont) return(0);
   rp->Font       = textFont;
   rp->TxHeight   = textFont->tf_YSize;
   rp->TxWidth    = textFont->tf_XSize;
   rp->TxBaseline = textFont->tf_Baseline;
   return(1);
}

/* The buffer: a struct AvailFontsHeader, the entries right after it (at
 * &afh[1], where callers look, so not necessarily aligned: written with
 * memcpy), then the names. Returns how many bytes short the buffer is,
 * or 0. */
LONG AvailFonts(STRPTR buffer, LONG bufBytes, LONG flags)
{
   struct AvailFontsHeader afh;
   struct AvailFonts       af;
   size_t entries = sizeof(afh) + sizeof(af);
   size_t need    = entries + sizeof(SHIM_FONT_NAME);
   UBYTE *buf     = (UBYTE *)buffer;

   if(!(flags & AFF_MEMORY))
   {
      /* Only the "ROM" font exists, and it is in memory */
      if(buffer && bufBytes >= (LONG)sizeof(afh))
      {
         afh.afh_NumEntries = 0;
         memcpy(buf, &afh, sizeof(afh));
         return(0);
      }
      return((LONG)sizeof(afh) - (bufBytes > 0 ? bufBytes : 0));
   }
   if(!buffer || bufBytes < (LONG)need)
      return((LONG)need - (bufBytes > 0 ? bufBytes : 0));

   memcpy(buf + entries, SHIM_FONT_NAME, sizeof(SHIM_FONT_NAME));
   afh.afh_NumEntries   = 1;
   memset(&af, 0, sizeof(af));
   af.af_Type           = AFF_MEMORY;
   af.af_Attr.ta_Name   = (STRPTR)(buf + entries);
   af.af_Attr.ta_YSize  = SHIM_FONT_H;
   af.af_Attr.ta_Style  = FS_NORMAL;
   af.af_Attr.ta_Flags  = FPF_ROMFONT | FPF_DESIGNED;
   memcpy(buf, &afh, sizeof(afh));
   memcpy(buf + sizeof(afh), &af, sizeof(af));
   return(0);
}
