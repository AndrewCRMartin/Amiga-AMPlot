/* "mylib:general.h" -> routines/general.h (the original library header).
 * The original headers have no include guards; this wrapper adds one,
 * shared by every alias of the same header. */
#ifndef SHIM_REAL_GENERAL_H
#define SHIM_REAL_GENERAL_H
/*
 * AMLib's index() returns the OFFSET of ch in string (-1 if absent);
 * glibc's index() returns a char *. MoG (rou2a.c:1106) and routines/
 * use AMLib's, so redirect the name before general.h declares it. The C
 * standard headers were all included earlier by amiga_compat.h, so
 * glibc's own declaration is unaffected. routines/general.c includes
 * this header too, so its definition is renamed the same way.
 */
#undef  index
#define index amlib_index
#include "../../../routines/general.h"
#endif
