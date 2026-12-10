/* "mylib:PDLib.h" -> routines/PDLib.h (the original library header).
 * The original headers have no include guards; this wrapper adds one,
 * shared by every alias of the same header. */
#ifndef SHIM_REAL_PDLIB_H
#define SHIM_REAL_PDLIB_H
#include "../../../routines/PDLib.h"
#endif
