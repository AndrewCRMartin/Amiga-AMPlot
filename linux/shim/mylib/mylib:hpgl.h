/* "mylib:hpgl.h" -> routines/HPGL.h (the original library header).
 * The original headers have no include guards; this wrapper adds one,
 * shared by every alias of the same header. */
#ifndef SHIM_REAL_HPGL_H
#define SHIM_REAL_HPGL_H
#include "../../../routines/HPGL.h"
#endif
