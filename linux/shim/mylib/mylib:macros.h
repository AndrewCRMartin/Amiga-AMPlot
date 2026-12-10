/* "mylib:macros.h" -> routines/macros.h (the original library header).
 * The original headers have no include guards; this wrapper adds one,
 * shared by every alias of the same header. */
#ifndef SHIM_REAL_MACROS_H
#define SHIM_REAL_MACROS_H
#include "../../../routines/macros.h"
#endif
