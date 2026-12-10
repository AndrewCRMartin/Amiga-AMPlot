/* Shim <sts/gadgetlib_protos.h> -> STSLib/GadgetLib_protos.h.
 * STSLib/GadgetLib.h includes it in lower case, which AmigaDOS's
 * case-insensitive file names allowed; this wrapper makes it resolve on
 * Linux without renaming the original, and adds an include guard. */
#ifndef SHIM_REAL_GADGETLIB_PROTOS_H
#define SHIM_REAL_GADGETLIB_PROTOS_H
#include "../../../../STSLib/GadgetLib_protos.h"
#endif
