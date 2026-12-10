/* "mylib:myio.h" -> routines/myio.h (the original library header).
 * The original headers have no include guards; this wrapper adds one,
 * shared by every alias of the same header. */
#ifndef SHIM_REAL_MYIO_H
#define SHIM_REAL_MYIO_H
#include "../../../routines/myio.h"
#endif
