/* Shim <proto/graphics.h>. GfxBase is declared extern only: MoG's mog.h
 * defines the variable itself. */
#ifndef PROTO_GRAPHICS_H
#define PROTO_GRAPHICS_H
#include <clib/graphics_protos.h>
#include <graphics/gfxbase.h>
extern struct GfxBase *GfxBase;
#endif
