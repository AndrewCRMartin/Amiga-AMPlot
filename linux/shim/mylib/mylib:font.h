/* "mylib:font.h" -> routines/font.h (the original library header).
 * The original headers have no include guards; this wrapper adds one,
 * shared by every alias of the same header. */
#ifndef SHIM_REAL_FONT_H
#define SHIM_REAL_FONT_H
#include "../../../routines/font.h"
#endif
