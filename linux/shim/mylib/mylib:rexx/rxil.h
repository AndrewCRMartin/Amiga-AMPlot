/* "mylib:rexx/rxil.h" -> routines/Rexx/rxil.h, the header of Rxil, the
 * ARexx Interface Library (Stormgate Software, S1 revision by SciTech;
 * linked as M:Rexx/rxil.lib). Of the three copies in the tree this is the
 * one that goes with rxil.lib: it alone declares PortName(), which
 * routines/Rexx/rxil_shell.c defines. It pulls in <rexx/storage.h>,
 * <rexx/errors.h> and <rexx/rxslib.h> from the shim.
 *
 * Its #pragma libcall lines are SAS/C-only; GCC ignores them (with
 * -Wunknown-pragmas, a warning). */
#ifndef SHIM_REAL_RXIL_H
#define SHIM_REAL_RXIL_H
#include "../../../../routines/Rexx/rxil.h"
#endif
