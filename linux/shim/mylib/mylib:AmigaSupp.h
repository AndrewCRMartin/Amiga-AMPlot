/* "mylib:AmigaSupp.h" -> routines/AmigaSupp.h (the original library header).
 * The original headers have no include guards; this wrapper adds one,
 * shared by every alias of the same header. */
#ifndef SHIM_REAL_AMIGASUPP_H
#define SHIM_REAL_AMIGASUPP_H
#include <graphics/gfxbase.h>
#include <intuition/intuition.h>

#include "../../../routines/AmigaSupp.h"
#endif
