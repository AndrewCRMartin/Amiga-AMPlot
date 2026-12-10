/* "mylib:amihelp.h" -> routines/AmiHelp.h (the original library header).
 * The original headers have no include guards; this wrapper adds one,
 * shared by every alias of the same header. */
#ifndef SHIM_REAL_AMIHELP_H
#define SHIM_REAL_AMIHELP_H
#include "../../../routines/AmiHelp.h"
#endif
