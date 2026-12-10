/* Shim <graphics/clip.h>: layers. routines/Make3D.c draws through a
 * requester's layer (req->ReqLayer->rp). Leading fields in NDK order;
 * the private remainder is omitted. */
#ifndef GRAPHICS_CLIP_H
#define GRAPHICS_CLIP_H
#include <graphics/gfx.h>

struct ClipRect;             /* opaque */

struct Layer {
   struct Layer     *front, *back;
   struct ClipRect  *ClipRect;
   struct RastPort  *rp;      /* the layer's own RastPort */
   struct Rectangle  bounds;
   /* remaining fields are private to layers.library: omitted */
};
#endif /* GRAPHICS_CLIP_H */
