/* Shim <proto/asl.h>. The base is declared extern only: programs define
 * it themselves (MoG: mog.h). */
#ifndef PROTO_ASL_H
#define PROTO_ASL_H
#include <clib/asl_protos.h>
#include <exec/libraries.h>
extern struct Library *AslBase;
#endif
