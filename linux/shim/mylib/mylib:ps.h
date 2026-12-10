/* "mylib:ps.h" -> routines/ps.h (the original library header).
 * The original headers have no include guards; this wrapper adds one,
 * shared by every alias of the same header. */
#ifndef SHIM_REAL_PS_H
#define SHIM_REAL_PS_H
#include "../../../routines/ps.h"
#endif
