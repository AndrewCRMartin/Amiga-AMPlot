/* Shim for SAS/C <m68881.h>: only included under #ifdef FPU, which the
 * Linux build never defines. <math.h> already provides everything. */
#ifndef SHIM_M68881_H
#define SHIM_M68881_H
#include <math.h>
#endif
