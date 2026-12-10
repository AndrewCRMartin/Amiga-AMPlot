/* Shim <exec/types.h>: the basic types live in amiga_compat.h. */
#ifndef SHIM_EXEC_TYPES_H
#define SHIM_EXEC_TYPES_H
#include "amiga_compat.h"

/* Storage-class words from the NDK's exec/types.h
 * (routines/GetAFile/getfile.c uses IMPORT). */
#ifndef GLOBAL
#define GLOBAL   extern
#endif
#ifndef IMPORT
#define IMPORT   extern
#endif
#ifndef STATIC
#define STATIC   static
#endif
#ifndef REGISTER
#define REGISTER register
#endif
#endif
