/* Shim <proto/icon.h>. The base is declared extern only: programs
 * define it themselves (AMPlot: current/amplot.h). */
#ifndef PROTO_ICON_H
#define PROTO_ICON_H
#include <clib/icon_protos.h>
#include <exec/libraries.h>
extern struct Library *IconBase;
#endif
