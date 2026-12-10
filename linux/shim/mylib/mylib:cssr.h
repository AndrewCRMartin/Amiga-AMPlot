/* "mylib:cssr.h" -> routines/cssr.h (the original library header).
 * The original headers have no include guards; this wrapper adds one,
 * shared by every alias of the same header. */
#ifndef SHIM_REAL_CSSR_H
#define SHIM_REAL_CSSR_H
#include "../../../routines/cssr.h"
#endif
