/* Shim <clib/alib_protos.h>: amiga.lib functions not covered by the
 * library prototype files. (The shim declares amiga.lib's CreatePort(),
 * CreateStdIO(), ... in clib/exec_protos.h.)
 *
 * SetRexxVar() sets an ARexx variable for the macro that sent message
 * (current/rexx.c:415). Declared so every call has a prototype; not yet
 * implemented by the shim. */
#ifndef CLIB_ALIB_PROTOS_H
#define CLIB_ALIB_PROTOS_H
#include <exec/types.h>
#include <exec/ports.h>

LONG SetRexxVar(struct Message *message, STRPTR varName, STRPTR value,
                LONG length);
#endif
