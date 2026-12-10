/* Shim <sts/stslib.h> -> STSLib/STSLib.h, STSLib's own header.
 *
 * On the Amiga it is installed as INCLUDE:sts/STSLib.h, and AmigaDOS
 * file names are case-insensitive: AMPlot (current/includes.h, ...) and
 * STSLib's sts_include.h include it as <sts/stslib.h>. This wrapper
 * makes that name resolve on Linux without renaming the original. */
#ifndef SHIM_REAL_STSLIB_H
#define SHIM_REAL_STSLIB_H
#include "../../../../STSLib/STSLib.h"
#endif
