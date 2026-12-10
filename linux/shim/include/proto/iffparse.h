/* Shim <proto/iffparse.h>. The base is declared extern only: programs
 * define it themselves (AMPlot: current/amplot.h). */
#ifndef PROTO_IFFPARSE_H
#define PROTO_IFFPARSE_H
#include <clib/iffparse_protos.h>
#include <exec/libraries.h>
extern struct Library *IFFParseBase;
#endif
