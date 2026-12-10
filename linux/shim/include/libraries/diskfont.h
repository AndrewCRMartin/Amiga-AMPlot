/* Shim <libraries/diskfont.h>: AvailFonts() buffer layout and flags
 * (NDK values). Used by current/fonts.c, which walks the buffer as an
 * AvailFontsHeader followed by afh_NumEntries struct AvailFonts.
 *
 * These are native structs (TextAttr holds a host pointer), so the
 * shim's AvailFonts() must fill the buffer in this host layout; it is
 * never read from or written to disk. */
#ifndef LIBRARIES_DISKFONT_H
#define LIBRARIES_DISKFONT_H
#include <exec/types.h>
#include <graphics/text.h>

#define MAXFONTPATH 256       /* including the terminating NUL          */

struct AvailFonts {
   UWORD           af_Type;   /* AFF_MEMORY, AFF_DISK, ...              */
   struct TextAttr af_Attr;
};

struct AvailFontsHeader {
   UWORD afh_NumEntries;      /* followed by that many struct AvailFonts */
};

#define AFB_MEMORY   0
#define AFF_MEMORY   (1<<0)
#define AFB_DISK     1
#define AFF_DISK     (1<<1)
#define AFB_SCALED   2
#define AFF_SCALED   (1<<2)
#define AFB_BITMAP   3
#define AFF_BITMAP   (1<<3)
#define AFB_TAGGED   16
#define AFF_TAGGED   (1L<<16)

/* AMPlot types its base as struct DiskfontBase * (current/amplot.h,
 * routines/font.c) and only ever casts it to struct Library *; the NDK
 * has no public layout for it, so it stays incomplete. */
struct DiskfontBase;
#endif /* LIBRARIES_DISKFONT_H */
