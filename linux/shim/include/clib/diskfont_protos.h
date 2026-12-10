/* Shim <clib/diskfont_protos.h> */
#ifndef CLIB_DISKFONT_PROTOS_H
#define CLIB_DISKFONT_PROTOS_H
#include <libraries/diskfont.h>

struct TextFont *OpenDiskFont(struct TextAttr *textAttr);
LONG  AvailFonts(STRPTR buffer, LONG bufBytes, LONG flags);
#endif
