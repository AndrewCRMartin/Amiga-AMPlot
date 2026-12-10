/* "Plots_protos.h" -> current/plots_protos.h. AmigaDOS file names are
 * case-insensitive: current/prototypes.h includes "Plots_protos.h", but
 * the file is plots_protos.h (the makefile also builds Plots.o from
 * plots.c). This alias makes the include resolve on a case-sensitive
 * file system without renaming the original. */
#ifndef SHIM_REAL_PLOTS_PROTOS_H
#define SHIM_REAL_PLOTS_PROTOS_H
#include "../../../current/plots_protos.h"
#endif
