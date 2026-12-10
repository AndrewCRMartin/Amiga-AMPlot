/* "mylib:pdb.h" -> routines/pdb.h (the original library header).
 * The original headers have no include guards; this wrapper adds one,
 * shared by every alias of the same header. */
#ifndef SHIM_REAL_PDB_H
#define SHIM_REAL_PDB_H
#include "../../../routines/pdb.h"
#endif
