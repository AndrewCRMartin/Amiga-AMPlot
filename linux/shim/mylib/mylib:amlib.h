/* "mylib:amlib.h" -> routines/AMLib.h (the original library header).
 * The original headers have no include guards; this wrapper adds one,
 * shared by every alias of the same header. */
#ifndef SHIM_REAL_AMLIB_H
#define SHIM_REAL_AMLIB_H
#include "../../../routines/AMLib.h"
#endif
