/* "mylib:biop.h" -> routines/biop.h (the original library header).
 * The original headers have no include guards; this wrapper adds one,
 * shared by every alias of the same header. */
#ifndef SHIM_REAL_BIOP_H
#define SHIM_REAL_BIOP_H
#include "../../../routines/biop.h"
#endif
