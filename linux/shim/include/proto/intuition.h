/* Shim <proto/intuition.h>. The library base is declared extern only:
 * MoG's mog.h defines the IntuitionBase variable itself. */
#ifndef PROTO_INTUITION_H
#define PROTO_INTUITION_H
#include <clib/intuition_protos.h>
#include <intuition/intuitionbase.h>
extern struct IntuitionBase *IntuitionBase;
#endif
