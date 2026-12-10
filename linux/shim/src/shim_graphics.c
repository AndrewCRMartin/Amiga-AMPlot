/* graphics.library on planar bitmaps: see <clib/graphics_protos.h> and
 * the model described in shim_internal.h.
 *
 * Draw modes: JAM1 draws the foreground pen only, JAM2 foreground and
 * background, COMPLEMENT inverts the bits of the planes in rp->Mask,
 * INVERSVID swaps a glyph's set and clear pixels. Draw() follows the
 * line pattern (SetDrPt): pixels for its 0 bits are left alone, or in
 * JAM2 drawn in BgPen, and the pattern carries on from one Draw() to the
 * next (rp->linpatcnt), as on the Amiga.
 *
 * Text uses the 8x8 font of the SDL2 test library (zlib licence), taken
 * from it once at start-up, in place of Topaz 8. Baseline is row 6. */
#include <SDL.h>
#include <SDL_test_font.h>
#include <math.h>
#include <amiga_host.h>
#include "shim_internal.h"

int shim_gfx_dirty = 1;

/* ================================================================ */
/* Font                                                              */
/* ================================================================ */
static UBYTE font[256][SHIM_FONT_H];
static int   font_ready = 0;

static void font_init(void)
{
   SDL_Surface  *surf;
   SDL_Renderer *r;
   int c, x, y;

   font_ready = 1;
   surf = SDL_CreateRGBSurfaceWithFormat(0, 16 * 8, 16 * 8, 32,
                                         SDL_PIXELFORMAT_ARGB8888);
   if(!surf) return;
   if((r = SDL_CreateSoftwareRenderer(surf)) != NULL)
   {
      SDL_SetRenderDrawColor(r, 0, 0, 0, 255);
      SDL_RenderClear(r);
      SDL_SetRenderDrawColor(r, 255, 255, 255, 255);
      for(c = 32; c < 256; c++)
         SDLTest_DrawCharacter(r, (c % 16) * 8, (c / 16) * 8, (Uint32)c);
      SDL_RenderPresent(r);
      SDL_LockSurface(surf);
      for(c = 32; c < 256; c++)
         for(y = 0; y < 8; y++)
         {
            UBYTE bits = 0;
            Uint32 *row = (Uint32 *)((Uint8 *)surf->pixels +
                          ((c / 16) * 8 + y) * surf->pitch) + (c % 16) * 8;
            for(x = 0; x < 8; x++)
               if((row[x] & 0x00FFFFFF) > 0x00404040) bits |= (UBYTE)(0x80 >> x);
            font[c][y] = bits;
         }
      SDL_UnlockSurface(surf);
      SDLTest_CleanupTextDrawing();
      SDL_DestroyRenderer(r);
   }
   SDL_FreeSurface(surf);
}

const UBYTE *shim_font_glyph(unsigned char c)
{
   if(!font_ready) font_init();
   return(font[c]);
}

/* ================================================================ */
/* Planar pixels                                                     */
/* ================================================================ */
int shim_bm_width(const struct BitMap *bm)
{
   return(bm->BytesPerRow * 8);
}

int shim_bm_get(const struct BitMap *bm, int x, int y)
{
   size_t off = (size_t)y * bm->BytesPerRow + (size_t)(x >> 3);
   UBYTE  bit = (UBYTE)(0x80 >> (x & 7));
   int    p, pen = 0;
   for(p = 0; p < bm->Depth && p < 8; p++)
      if(bm->Planes[p] && (bm->Planes[p][off] & bit)) pen |= 1 << p;
   return(pen);
}

/* ---------------------------------------------------------------- */
/* Fine pictures (see struct ShimFine in shim_internal.h)            */
/* ---------------------------------------------------------------- */
static struct ShimFine *fines = NULL;

struct ShimFine *shim_fine_of(const struct BitMap *bm)
{
   struct ShimFine *f;
   for(f = fines; f; f = f->next)
      if(f->bm == bm) return(f);
   return(NULL);
}

/* A bitmap may have one fine picture for each scale */
struct ShimFine *shim_fine_find(const struct BitMap *bm, int fx, int fy)
{
   struct ShimFine *f;
   for(f = fines; f; f = f->next)
      if(f->bm == bm && f->fx == fx && f->fy == fy) return(f);
   return(NULL);
}

/* bm gets fine pictures of the scales `like` has */
static void fine_attach_like(struct BitMap *bm, const struct BitMap *like)
{
   struct ShimFine *f;
   for(f = fines; f; f = f->next)
      if(f->bm == like && !shim_fine_find(bm, f->fx, f->fy))
         shim_fine_attach_part(bm, f->fx, f->fy, f->width, f->w, f->h);
}

struct ShimFine *shim_fine_attach(struct BitMap *bm, int fx, int fy,
                                  int width)
{
   return(shim_fine_attach_part(bm, fx, fy, width, 0, 0));
}

/* The same, for the bitmap's top left w x h only (0: all of it) */
struct ShimFine *shim_fine_attach_part(struct BitMap *bm, int fx, int fy,
                                       int width, int w, int h)
{
   struct ShimFine *f;
   if(w < 1 || w > shim_bm_width(bm)) w = shim_bm_width(bm);
   if(h < 1 || h > bm->Rows)          h = bm->Rows;

   if(fx < 1 || fy < 1 || w < 1 || h < 1) return(NULL);
   if((f = shim_fine_find(bm, fx, fy)) != NULL)
   {
      f->width = width < 1 ? 1 : width;
      return(f);
   }
   if(!(f = calloc(1, sizeof(*f)))) return(NULL);
   f->bm = bm; f->w = w; f->h = h; f->fx = fx; f->fy = fy;
   f->width = width < 1 ? 1 : width;
   f->cell  = calloc((size_t)w * h, 1);
   f->pix   = calloc((size_t)w * fx * h * fy, 1);
   f->mix   = calloc((size_t)w * fx * h * fy, 1);
   f->under = calloc((size_t)w * fx * h * fy, 1);
   if(!f->cell || !f->pix || !f->mix || !f->under)
   {
      free(f->cell); free(f->pix); free(f->mix); free(f->under); free(f);
      return(NULL);
   }
   f->next = fines;
   fines = f;
   return(f);
}

void shim_fine_detach(const struct BitMap *bm)
{
   struct ShimFine **pp = &fines, *f;
   while((f = *pp) != NULL)
      if(f->bm == bm)
      {
         *pp = f->next;
         free(f->cell); free(f->pix); free(f->mix); free(f->under); free(f);
         shim_gfx_dirty = 1;
      }
      else pp = &f->next;
}

/* Bitmap pixel (x, y) is shown plain again */
static void fine_coarsen(const struct BitMap *bm, int x, int y)
{
   struct ShimFine *f;
   for(f = fines; f; f = f->next)
      if(f->bm == bm && x >= 0 && y >= 0 && x < f->w && y < f->h)
         f->cell[(size_t)y * f->w + x] = 0;
}

/* Show bitmap pixel (x, y) from the fine picture; if it was plain, its
 * fine pixels start as `pen` all over */
/* Whether (x, y) is in f: it may cover only part of its bitmap */
static int fine_in(const struct ShimFine *f, int x, int y)
{
   return(x >= 0 && y >= 0 && x < f->w && y < f->h);
}

/* (x, y) becomes fine, if it is not: FALSE if it is outside f */
static int fine_begin(struct ShimFine *f, int x, int y, int pen)
{
   size_t W = (size_t)f->w * f->fx, o;
   int    j;
   if(!fine_in(f, x, y)) return(FALSE);
   if(f->cell[(size_t)y * f->w + x]) return(TRUE);
   o = (size_t)y * f->fy * W + (size_t)x * f->fx;
   for(j = 0; j < f->fy; j++, o += W)
   {
      memset(f->pix + o, pen, (size_t)f->fx);
      memset(f->mix + o, 0, (size_t)f->fx);
   }
   f->cell[(size_t)y * f->w + x] = 1;
   return(TRUE);
}

/* After copying pixel (sx, sy) of src to (dx, dy) of dst, copy its fine
 * pixels too where both have them */
static void fine_copy(const struct BitMap *src, int sx, int sy,
                      const struct BitMap *dst, int dx, int dy)
{
   struct ShimFine *sf, *df;
   size_t SW, DW;
   int    j;
   for(sf = fines; sf; sf = sf->next)
   {
      if(sf->bm != src || !(df = shim_fine_find(dst, sf->fx, sf->fy)) ||
         sx < 0 || sy < 0 || sx >= sf->w || sy >= sf->h ||
         dx < 0 || dy < 0 || dx >= df->w || dy >= df->h ||
         !sf->cell[(size_t)sy * sf->w + sx]) continue;
      SW = (size_t)sf->w * sf->fx;
      DW = (size_t)df->w * df->fx;
      for(j = 0; j < sf->fy; j++)
      {
         size_t d = ((size_t)dy * df->fy + j) * DW + (size_t)dx * df->fx;
         size_t o = ((size_t)sy * sf->fy + j) * SW + (size_t)sx * sf->fx;
         memcpy(df->pix + d, sf->pix + o, (size_t)sf->fx);
         memcpy(df->mix + d, sf->mix + o, (size_t)sf->fx);
         memcpy(df->under + d, sf->under + o, (size_t)sf->fx);
      }
      df->cell[(size_t)dy * df->w + dx] = 1;
   }
}

static void plane_op(struct BitMap *bm, int x, int y, int op, int pen,
                     UBYTE mask)
{
   size_t off = (size_t)y * bm->BytesPerRow + (size_t)(x >> 3);
   UBYTE  bit = (UBYTE)(0x80 >> (x & 7));
   int    p;
   for(p = 0; p < bm->Depth && p < 8; p++)
   {
      PLANEPTR pl = bm->Planes[p];
      if(!pl || !(mask & (1 << p))) continue;
      if(op == SHIM_OP_XOR)   pl[off] ^= bit;
      else if(pen & (1 << p)) pl[off] |= bit;
      else                    pl[off] &= (UBYTE)~bit;
   }
   if(fines) fine_coarsen(bm, x, y);
   shim_gfx_dirty = 1;
}

void shim_bm_put(struct BitMap *bm, int x, int y, int pen, UBYTE mask)
{
   if(x < 0 || y < 0 || x >= shim_bm_width(bm) || y >= bm->Rows) return;
   plane_op(bm, x, y, SHIM_OP_PEN, pen, mask);
}

BOOL shim_bm_alloc(struct BitMap *bm, int depth, int w, int h)
{
   int p;
   InitBitMap(bm, depth, w, h);
   for(p = 0; p < depth; p++)
   {
      if(!(bm->Planes[p] = AllocRaster((ULONG)w, (ULONG)h)))
      {
         shim_bm_free(bm);
         return(FALSE);
      }
   }
   return(TRUE);
}

void shim_bm_free(struct BitMap *bm)
{
   int p;
   shim_fine_detach(bm);
   for(p = 0; p < 8; p++)
   {
      if(bm->Planes[p]) FreeRaster(bm->Planes[p], (ULONG)shim_bm_width(bm),
                                   (ULONG)bm->Rows);
      bm->Planes[p] = NULL;
   }
}

void shim_bm_copy(const struct BitMap *src, int sx, int sy,
                  struct BitMap *dst, int dx, int dy, int w, int h)
{
   int i, j;
   for(j = 0; j < h; j++)
      for(i = 0; i < w; i++)
      {
         int x = sx + i, y = sy + j;
         if(x < 0 || y < 0 || x >= shim_bm_width(src) || y >= src->Rows)
            continue;
         shim_bm_put(dst, dx + i, dy + j, shim_bm_get(src, x, y), 0xFF);
         fine_copy(src, x, y, dst, dx + i, dy + j);
      }
}

/* ================================================================ */
/* RastPort drawing: layers, clipping, covers                        */
/* ================================================================ */
/* The cover that holds what lies at (x, y) for something at depth z:
 * the lowest cover in front of z containing the point, or NULL. */
static struct ShimCover *cover_at(struct ShimScreen *s, int z, int x, int y)
{
   struct ShimCover *c, *best = NULL;
   for(c = s->covers; c; c = c->next)
      if(c->z > z && x >= c->x && y >= c->y && x < c->x + c->w &&
         y < c->y + c->h && (!best || c->z < best->z))
         best = c;
   return(best);
}

/* The bitmap that holds pixel (x, y) of screen `s` as seen from depth
 * z, with (x, y) made relative to it; NULL outside it. */
static struct BitMap *screen_target(struct ShimScreen *s, int z, int *x,
                                    int *y)
{
   struct BitMap    *bm = &s->screen.BitMap;
   struct ShimCover *c  = s->covers ? cover_at(s, z, *x, *y) : NULL;
   if(c) { bm = &c->save; *x -= c->x; *y -= c->y; }
   if(*x < 0 || *y < 0 || *x >= shim_bm_width(bm) || *y >= bm->Rows)
      return(NULL);
   return(bm);
}

/* Write one pixel of screen `s`'s bitmap as seen from depth z. */
static void screen_put(struct ShimScreen *s, int z, int x, int y, int op,
                       int pen, UBYTE mask)
{
   struct BitMap *bm = screen_target(s, z, &x, &y);
   if(bm) plane_op(bm, x, y, op, pen, mask);
}

struct BitMap *shim_screen_source(struct ShimScreen *s, int z, int *x,
                                  int *y)
{
   return(screen_target(s, z, x, y));
}

int shim_screen_get(struct ShimScreen *s, int z, int x, int y)
{
   struct ShimCover *c = s->covers ? cover_at(s, z, x, y) : NULL;
   if(c) return(shim_bm_get(&c->save, x - c->x, y - c->y));
   if(x < 0 || y < 0 || x >= shim_bm_width(&s->screen.BitMap) ||
      y >= s->screen.BitMap.Rows) return(0);
   return(shim_bm_get(&s->screen.BitMap, x, y));
}

void shim_screen_put(struct ShimScreen *s, int z, int x, int y, int pen)
{
   screen_put(s, z, x, y, SHIM_OP_PEN, pen, 0xFF);
}

BOOL shim_screen_save(struct ShimScreen *s, int z, int x, int y,
                      struct BitMap *bm, int w, int h)
{
   int i, j;
   if(!shim_bm_alloc(bm, s->screen.BitMap.Depth, w, h)) return(FALSE);
   if(fines) fine_attach_like(bm, &s->screen.BitMap);
   for(j = 0; j < h; j++)
      for(i = 0; i < w; i++)
      {
         int sx = x + i, sy = y + j;
         struct BitMap *from = screen_target(s, z, &sx, &sy);
         if(!from) continue;
         shim_bm_put(bm, i, j, shim_bm_get(from, sx, sy), 0xFF);
         fine_copy(from, sx, sy, bm, i, j);
      }
   return(TRUE);
}

void shim_screen_restore(struct ShimScreen *s, int z, int x, int y,
                         const struct BitMap *bm)
{
   int i, j;
   for(j = 0; j < bm->Rows; j++)
      for(i = 0; i < shim_bm_width(bm); i++)
      {
         int dx = x + i, dy = y + j;
         struct BitMap *to = screen_target(s, z, &dx, &dy);
         if(!to) continue;
         plane_op(to, dx, dy, SHIM_OP_PEN, shim_bm_get(bm, i, j), 0xFF);
         fine_copy(bm, i, j, to, dx, dy);
      }
}

/* The bitmap that a RastPort's pixel (x, y) is written to (the layer's
 * origin, clipping and covers applied), with (x, y) made relative to it;
 * NULL where it is clipped. */
static struct BitMap *rp_target(struct RastPort *rp, int *x, int *y)
{
   struct ShimLayer *l = (struct ShimLayer *)rp->Layer;
   struct BitMap    *bm = rp->BitMap;

   if(!bm) return(NULL);
   if(l)
   {
      *x += l->layer.bounds.MinX;
      *y += l->layer.bounds.MinY;
      if(*x < l->layer.bounds.MinX || *x > l->layer.bounds.MaxX ||
         *y < l->layer.bounds.MinY || *y > l->layer.bounds.MaxY)
         return(NULL);
      if(l->screen && bm == &l->screen->screen.BitMap)
         return(screen_target(l->screen, l->z, x, y));
   }
   if(*x < 0 || *y < 0 || *x >= shim_bm_width(bm) || *y >= bm->Rows)
      return(NULL);
   return(bm);
}

void shim_rp_pixel(struct RastPort *rp, int x, int y, int op, int pen)
{
   struct BitMap *bm = rp_target(rp, &x, &y);
   if(bm) plane_op(bm, x, y, op, pen, rp->Mask);
}

int shim_rp_read(struct RastPort *rp, int x, int y)
{
   struct ShimLayer *l = (struct ShimLayer *)rp->Layer;
   struct BitMap    *bm = rp->BitMap;

   if(!bm) return(-1);
   if(l)
   {
      x += l->layer.bounds.MinX;
      y += l->layer.bounds.MinY;
      if(x < l->layer.bounds.MinX || x > l->layer.bounds.MaxX ||
         y < l->layer.bounds.MinY || y > l->layer.bounds.MaxY) return(-1);
   }
   if(x < 0 || y < 0 || x >= shim_bm_width(bm) || y >= bm->Rows) return(-1);
   if(l && l->screen && bm == &l->screen->screen.BitMap)
      return(shim_screen_get(l->screen, l->z, x, y));
   return(shim_bm_get(bm, x, y));
}

void shim_rp_rect(struct RastPort *rp, int x0, int y0, int x1, int y1,
                  int op, int pen)
{
   int x, y;
   if(x0 > x1) { x = x0; x0 = x1; x1 = x; }
   if(y0 > y1) { y = y0; y0 = y1; y1 = y; }
   /* Clip to the bitmap/layer first so huge rectangles stay cheap */
   if(rp->Layer)
   {
      struct Rectangle *b = &rp->Layer->bounds;
      if(x0 < 0) x0 = 0;
      if(y0 < 0) y0 = 0;
      if(x1 > b->MaxX - b->MinX) x1 = b->MaxX - b->MinX;
      if(y1 > b->MaxY - b->MinY) y1 = b->MaxY - b->MinY;
   }
   else if(rp->BitMap)
   {
      if(x0 < 0) x0 = 0;
      if(y0 < 0) y0 = 0;
      if(x1 >= shim_bm_width(rp->BitMap)) x1 = shim_bm_width(rp->BitMap) - 1;
      if(y1 >= rp->BitMap->Rows) y1 = rp->BitMap->Rows - 1;
   }
   for(y = y0; y <= y1; y++)
      for(x = x0; x <= x1; x++)
         shim_rp_pixel(rp, x, y, op, pen);
}

/* ---------------------------------------------------------------- */
/* Area patterns (SetAfPt): RectFill() and AreaEnd()                 */
/* ---------------------------------------------------------------- */
/* As on the Amiga: AreaPtSz n >= 0 is a pattern of 2^n rows of 16
 * pixels, a 1 bit drawn in FgPen and a 0 bit left alone (JAM1), drawn in
 * BgPen (JAM2) or, in COMPLEMENT, a 1 bit complements; INVERSVID swaps
 * 1s and 0s. n < 0 is a multicolour pattern of 2^-n rows a bitplane, one
 * after another, giving each pixel's pen. The pattern is aligned to the
 * bitmap, not the window, as the blitter draws it. No pattern (AreaPtrn
 * NULL): solid FgPen (COMPLEMENT: complemented). */
/* Patterns' pixel size: HostScale() in a host-pixel window */
static int pattern_scale(const struct RastPort *rp)
{
   const struct ShimLayer *l = (const struct ShimLayer *)rp->Layer;
   return(l && l->pscale > 1 ? l->pscale : 1);
}

static void fill_pixel(struct RastPort *rp, int x, int y)
{
   const UWORD *pat = rp->AreaPtrn;
   int ax = x, ay = y, mode = rp->DrawMode;

   if(!pat)
   {
      shim_rp_pixel(rp, x, y, (mode & COMPLEMENT) ? SHIM_OP_XOR : SHIM_OP_PEN,
                    (UBYTE)rp->FgPen);
      return;
   }
   if(rp->Layer)
   {
      ax += rp->Layer->bounds.MinX;
      ay += rp->Layer->bounds.MinY;
   }
   if(pattern_scale(rp) > 1)
   {
      ax /= pattern_scale(rp);
      ay /= pattern_scale(rp);
   }
   if(rp->AreaPtSz >= 0)
   {
      int rows = 1 << (rp->AreaPtSz > 15 ? 15 : rp->AreaPtSz);
      int bit  = (pat[ay & (rows - 1)] >> (15 - (ax & 15))) & 1;
      if(mode & INVERSVID) bit = !bit;
      if(mode & COMPLEMENT)
      {
         if(bit) shim_rp_pixel(rp, x, y, SHIM_OP_XOR, 0);
      }
      else if(bit)        shim_rp_pixel(rp, x, y, SHIM_OP_PEN, (UBYTE)rp->FgPen);
      else if(mode & JAM2) shim_rp_pixel(rp, x, y, SHIM_OP_PEN, (UBYTE)rp->BgPen);
   }
   else
   {
      int n     = -rp->AreaPtSz > 15 ? 15 : -rp->AreaPtSz;
      int rows  = 1 << n, row = ay & (rows - 1), b = 15 - (ax & 15);
      int depth = rp->BitMap ? rp->BitMap->Depth : 1, p, pen = 0;
      for(p = 0; p < depth && p < 8; p++)
         pen |= ((pat[p * rows + row] >> b) & 1) << p;
      if(mode & COMPLEMENT)
      {
         if(pen) shim_rp_pixel(rp, x, y, SHIM_OP_XOR, 0);
      }
      else shim_rp_pixel(rp, x, y, SHIM_OP_PEN, pen);
   }
}

static void fill_rect(struct RastPort *rp, int x0, int y0, int x1, int y1)
{
   int x, y;
   if(!rp->AreaPtrn)
   {
      shim_rp_rect(rp, x0, y0, x1, y1,
                   (rp->DrawMode & COMPLEMENT) ? SHIM_OP_XOR : SHIM_OP_PEN,
                   (UBYTE)rp->FgPen);
      return;
   }
   if(x0 > x1) { x = x0; x0 = x1; x1 = x; }
   if(y0 > y1) { y = y0; y0 = y1; y1 = y; }
   if(rp->Layer)
   {
      struct Rectangle *b = &rp->Layer->bounds;
      if(x0 < 0) x0 = 0;
      if(y0 < 0) y0 = 0;
      if(x1 > b->MaxX - b->MinX) x1 = b->MaxX - b->MinX;
      if(y1 > b->MaxY - b->MinY) y1 = b->MaxY - b->MinY;
   }
   else if(rp->BitMap)
   {
      if(x0 < 0) x0 = 0;
      if(y0 < 0) y0 = 0;
      if(x1 >= shim_bm_width(rp->BitMap)) x1 = shim_bm_width(rp->BitMap) - 1;
      if(y1 >= rp->BitMap->Rows) y1 = rp->BitMap->Rows - 1;
   }
   for(y = y0; y <= y1; y++)
      for(x = x0; x <= x1; x++)
         fill_pixel(rp, x, y);
}

/* An area's boundary in the pattern (AreaEnd) */
static void fill_line(struct RastPort *rp, int x0, int y0, int x1, int y1)
{
   int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
   int dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1, err = dx + dy, e2;
   for(;;)
   {
      fill_pixel(rp, x0, y0);
      if(x0 == x1 && y0 == y1) break;
      e2 = 2 * err;
      if(e2 >= dy) { err += dy; x0 += sx; }
      if(e2 <= dx) { err += dx; y0 += sy; }
   }
}

void shim_rp_line(struct RastPort *rp, int x0, int y0, int x1, int y1,
                  int op, int pen)
{
   int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
   int dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
   int err = dx + dy, e2;
   for(;;)
   {
      shim_rp_pixel(rp, x0, y0, op, pen);
      if(x0 == x1 && y0 == y1) break;
      e2 = 2 * err;
      if(e2 >= dy) { err += dy; x0 += sx; }
      if(e2 <= dx) { err += dx; y0 += sy; }
   }
}

/* The line pattern (SetDrPt) for pixel k of a Draw(): FALSE if it is not
 * drawn, else TRUE with *pen the pen for it */
static BOOL pattern_pen(const struct RastPort *rp, int k, int op, int *pen)
{
   const struct ShimLayer *l = (const struct ShimLayer *)rp->Layer;
   int ps = pattern_scale(rp), cnt;
   if(ps > 1) k = (l->patsub + k) / ps;
   cnt = ((rp->linpatcnt - k) % 16 + 16) % 16;
   if((rp->LinePtrn >> cnt) & 1) return(TRUE);
   if(op == SHIM_OP_XOR || (rp->DrawMode & 0x03) != JAM2) return(FALSE);
   *pen = (UBYTE)rp->BgPen;
   return(TRUE);
}

/* Draw() on a bitmap with a fine picture: the line goes into the bitmap
 * as shim_rp_line() draws it, and into the fine picture as a thin line
 * between the centres of its end pixels. Pixels the thin line crosses
 * (whether or not the coarse line set them) are shown from the fine
 * picture, so the coarse line itself is not seen. In COMPLEMENT mode the
 * thin line is one fine pixel wide, so drawing it twice undoes it. */
static int floor_div(int a, int b)
{
   return(a >= 0 ? a / b : -((-a + b - 1) / b));
}

static void fine_plot(struct RastPort *rp, int fx, int fy, int X, int Y,
                      int op, int pen)
{
   int x = floor_div(X, fx), y = floor_div(Y, fy);
   int sx = X - x * fx, sy = Y - y * fy;
   struct BitMap   *bm = rp_target(rp, &x, &y);
   struct ShimFine *f;
   UBYTE *p, m;

   if(!bm || !(f = shim_fine_find(bm, fx, fy)) ||
      !fine_begin(f, x, y, shim_bm_get(bm, x, y))) return;
   m = (UBYTE)(rp->Mask & (bm->Depth >= 8 ? 0xFF : (1 << bm->Depth) - 1));
   p = f->pix + ((size_t)y * fy + sy) * ((size_t)f->w * fx) +
       (size_t)x * fx + sx;
   if(op == SHIM_OP_XOR) *p ^= m;
   else                  *p = (UBYTE)((*p & ~m) | (pen & m));
   f->mix[p - f->pix] = 0;
   shim_gfx_dirty = 1;
}

/* ---------------------------------------------------------------- */
/* Fine text (see shim_internal.h)                                   */
/* ---------------------------------------------------------------- */
/* The fine picture a RastPort draws into: a host-pixel window's is the
 * screen's of scale 1 (antialiased text only), any other's the one of
 * the scale the screen is shown at */
const struct ShimFine *shim_fine_rp(struct RastPort *rp)
{
   const struct ShimLayer *l;
   struct ShimFine *f;
   if(!fines || !rp || !rp->BitMap) return(NULL);
   l = (const struct ShimLayer *)rp->Layer;
   if(l && l->host) return(shim_fine_find(rp->BitMap, 1, 1));
   for(f = fines; f; f = f->next)
      if(f->bm == rp->BitMap && (f->fx > 1 || f->fy > 1)) return(f);
   return(NULL);
}

void shim_fine_text_box(struct RastPort *rp, int x0, int y0, int x1, int y1)
{
   const struct ShimFine *rf = shim_fine_rp(rp);
   int x, y;
   if(!rf) return;
   for(y = y0; y <= y1; y++)
      for(x = x0; x <= x1; x++)
      {
         int bx = x, by = y;
         struct BitMap   *bm = rp_target(rp, &bx, &by);
         struct ShimFine *f = bm ? shim_fine_find(bm, rf->fx, rf->fy) : NULL;
         if(f) fine_begin(f, bx, by, shim_bm_get(bm, bx, by));
      }
}

void shim_fine_text_pixel(struct RastPort *rp, int x, int y, int pen)
{
   const struct ShimFine *rf = shim_fine_rp(rp);
   struct BitMap   *bm = rp_target(rp, &x, &y);
   struct ShimFine *f;
   int was;
   if(!bm) return;
   f = rf ? shim_fine_find(bm, rf->fx, rf->fy) : NULL;
   was = f && fine_in(f, x, y) && f->cell[(size_t)y * f->w + x];
   plane_op(bm, x, y, SHIM_OP_PEN, pen, rp->Mask);
   if(was) f->cell[(size_t)y * f->w + x] = 1;
}

void shim_fine_text_cover(struct RastPort *rp, int X, int Y, int pen,
                          int cov)
{
   const struct ShimFine *rf = shim_fine_rp(rp);
   struct BitMap   *bm;
   struct ShimFine *f;
   int    x, y;
   size_t o;

   if(!rf || cov <= 0) return;
   x = floor_div(X, rf->fx);
   y = floor_div(Y, rf->fy);
   X -= x * rf->fx;
   Y -= y * rf->fy;
   if(!(bm = rp_target(rp, &x, &y)) ||
      !(f = shim_fine_find(bm, rf->fx, rf->fy)) ||
      !fine_begin(f, x, y, shim_bm_get(bm, x, y))) return;
   o = ((size_t)y * f->fy + Y) * ((size_t)f->w * f->fx) +
       (size_t)x * f->fx + X;
   pen &= rp->Mask;
   if(cov >= 255)        f->mix[o] = 0;
   else if(!f->mix[o])
   {
      f->under[o] = f->pix[o];
      f->mix[o]   = (UBYTE)(255 - cov);
   }
   else                  /* over an edge already: less of what is under */
      f->mix[o] = (UBYTE)(f->mix[o] * (255 - cov) / 255);
   f->pix[o] = (UBYTE)pen;
   shim_gfx_dirty = 1;
}

static void fine_line(struct RastPort *rp, const struct ShimFine *rf,
                      int x0, int y0, int x1, int y1, int op, int pen)
{
   int fx = rf->fx, fy = rf->fy;
   int wd = op == SHIM_OP_XOR ? 1 : rf->width;
   int lo = (wd - 1) / 2, i, j;
   int X0 = x0 * fx + fx / 2, Y0 = y0 * fy + fy / 2;
   int X1 = x1 * fx + fx / 2, Y1 = y1 * fy + fy / 2;
   int dx = abs(X1 - X0), sx = X0 < X1 ? 1 : -1;
   int dy = -abs(Y1 - Y0), sy = Y0 < Y1 ? 1 : -1;
   int err = dx + dy, e2;
   int x = x0, y = y0, cdx = abs(x1 - x0), csx = x0 < x1 ? 1 : -1;
   int cdy = -abs(y1 - y0), csy = y0 < y1 ? 1 : -1, cerr = cdx + cdy;
   int k = 0, steps = cdx > -cdy ? cdx : -cdy, n = dx > -dy ? dx : -dy;
   int fpen = pen, s;

   /* The bitmap, as on the Amiga; pixels already fine stay fine */
   for(;; k++)
   {
      int bx = x, by = y;
      struct BitMap *bm = (pen = fpen, pattern_pen(rp, k, op, &pen))
                          ? rp_target(rp, &bx, &by) : NULL;
      if(bm)
      {
         struct ShimFine *f = shim_fine_find(bm, fx, fy);
         int was = f && fine_in(f, bx, by) &&
                   f->cell[(size_t)by * f->w + bx];
         int old = f ? shim_bm_get(bm, bx, by) : 0;
         plane_op(bm, bx, by, op, pen, rp->Mask);
         if(f)
         {
            if(was) f->cell[(size_t)by * f->w + bx] = 1;
            else    fine_begin(f, bx, by, old);
         }
      }
      if(x == x1 && y == y1) break;
      e2 = 2 * cerr;
      if(e2 >= cdy) { cerr += cdy; x += csx; }
      if(e2 <= cdx) { cerr += cdx; y += csy; }
   }
   /* The thin line, in the pattern of the bitmap's pixel it is beside */
   for(s = 0;; s++)
   {
      pen = fpen;
      if(pattern_pen(rp, n ? (s * steps + n / 2) / n : 0, op, &pen))
         for(j = 0; j < wd; j++)
            for(i = 0; i < wd; i++)
               fine_plot(rp, fx, fy, X0 - lo + i, Y0 - lo + j, op, pen);
      if(X0 == X1 && Y0 == Y1) break;
      e2 = 2 * err;
      if(e2 >= dy) { err += dy; X0 += sx; }
      if(e2 <= dx) { err += dx; Y0 += sy; }
   }
}

void shim_rp_text(struct RastPort *rp, int x, int top, const char *s, int n,
                  int fg, int bg, int mode)
{
   shim_rp_text_sized(rp, x, top, s, n, fg, bg, mode, SHIM_FONT_W,
                      SHIM_FONT_H);
}

/* The built-in font's rows 0..SHIM_FONT_BASELINE are above the line:
 * scaled to ch rows, the last row that samples one of them. */
int shim_font_baseline(int ch)
{
   if(ch <= 0) ch = SHIM_FONT_H;
   return(((SHIM_FONT_BASELINE + 1) * ch + SHIM_FONT_H - 1) / SHIM_FONT_H - 1);
}

/* Each glyph cell is cw x ch pixels, each pixel taking the font pixel
 * under it (nearest neighbour): whole multiples of 8 are exact. */
void shim_rp_text_sized(struct RastPort *rp, int x, int top, const char *s,
                        int n, int fg, int bg, int mode, int cw, int ch)
{
   int i, r, b;
   if(cw <= 0) cw = SHIM_FONT_W;
   if(ch <= 0) ch = SHIM_FONT_H;
   if(fines && shim_fine_cell_text(rp, x, top, s, n, fg, bg, mode, cw, ch))
      return;
   for(i = 0; i < n; i++)
   {
      const UBYTE *g = shim_font_glyph((unsigned char)s[i]);
      for(r = 0; r < ch; r++)
         for(b = 0; b < cw; b++)
         {
            int sr = r * SHIM_FONT_H / ch, sb = b * SHIM_FONT_W / cw;
            int on = (g[sr] >> (7 - sb)) & 1;
            int px = x + i * cw + b, py = top + r;
            if(mode & INVERSVID) on = !on;
            if(mode & COMPLEMENT)
            {
               if(on) shim_rp_pixel(rp, px, py, SHIM_OP_XOR, 0);
            }
            else if(on)          shim_rp_pixel(rp, px, py, SHIM_OP_PEN, fg);
            else if(mode & JAM2) shim_rp_pixel(rp, px, py, SHIM_OP_PEN, bg);
         }
   }
}

void shim_rp_image(struct RastPort *rp, struct Image *im, int x, int y)
{
   for(; im; im = im->NextImage)
   {
      int wpr = (im->Width + 15) / 16, i, j, p;
      for(j = 0; j < im->Height; j++)
         for(i = 0; i < im->Width; i++)
         {
            int pen = 0, k = 0;
            for(p = 0; p < 8; p++)
            {
               if(im->PlanePick & (1 << p))
               {
                  if(k < im->Depth && im->ImageData)
                  {
                     UWORD w = im->ImageData[((size_t)k * im->Height + j) * wpr
                                             + i / 16];
                     if(w & (0x8000 >> (i & 15))) pen |= 1 << p;
                  }
                  k++;
               }
               else if(im->PlaneOnOff & (1 << p)) pen |= 1 << p;
            }
            shim_rp_pixel(rp, x + im->LeftEdge + i, y + im->TopEdge + j,
                          SHIM_OP_PEN, pen);
         }
   }
}

/* ================================================================ */
/* Covers                                                            */
/* ================================================================ */
struct ShimCover *shim_cover_add(struct ShimScreen *s, int x, int y,
                                 int w, int h, int z)
{
   struct ShimCover *c;
   int i, j;

   if(x < 0) { w += x; x = 0; }
   if(y < 0) { h += y; y = 0; }
   if(x + w > s->screen.Width)  w = s->screen.Width - x;
   if(y + h > s->screen.Height) h = s->screen.Height - y;
   if(w <= 0 || h <= 0) w = h = 1;
   if(!(c = calloc(1, sizeof(*c)))) return(NULL);
   if(!shim_bm_alloc(&c->save, s->screen.BitMap.Depth, w, h))
   {
      free(c);
      return(NULL);
   }
   c->x = x; c->y = y; c->w = w; c->h = h; c->z = z;
   if(fines) fine_attach_like(&c->save, &s->screen.BitMap);
   /* Save what is visible there now, as seen from just below z */
   for(j = 0; j < h; j++)
      for(i = 0; i < w; i++)
      {
         int sx = x + i, sy = y + j;
         struct BitMap *from = screen_target(s, z, &sx, &sy);
         if(!from) continue;
         shim_bm_put(&c->save, i, j, shim_bm_get(from, sx, sy), 0xFF);
         fine_copy(from, sx, sy, &c->save, i, j);
      }
   c->next = s->covers;
   s->covers = c;
   return(c);
}

void shim_cover_remove(struct ShimScreen *s, struct ShimCover *c)
{
   struct ShimCover **pp;
   int i, j;
   if(!c) return;
   for(pp = &s->covers; *pp; pp = &(*pp)->next)
      if(*pp == c) { *pp = c->next; break; }
   /* Put the saved pixels back, under anything still in front */
   for(j = 0; j < c->h; j++)
      for(i = 0; i < c->w; i++)
      {
         int dx = c->x + i, dy = c->y + j;
         struct BitMap *to = screen_target(s, c->z, &dx, &dy);
         if(!to) continue;
         plane_op(to, dx, dy, SHIM_OP_PEN, shim_bm_get(&c->save, i, j), 0xFF);
         fine_copy(&c->save, i, j, to, dx, dy);
      }
   shim_bm_free(&c->save);
   free(c);
}

/* ================================================================ */
/* graphics.library                                                  */
/* ================================================================ */
void SetAPen(struct RastPort *rp, ULONG pen)     { rp->FgPen = (BYTE)pen; }
void SetBPen(struct RastPort *rp, ULONG pen)     { rp->BgPen = (BYTE)pen; }
void SetDrMd(struct RastPort *rp, ULONG drawMode){ rp->DrawMode = (BYTE)drawMode; }

void Move(struct RastPort *rp, LONG x, LONG y)
{
   rp->cp_x = (WORD)x;
   rp->cp_y = (WORD)y;
}

/* SetLineWidth() (amiga_host.h): Draw()'s lines this many pixels wide */
void SetLineWidth(struct RastPort *rp, LONG width)
{
   if(!rp) return;
   if(width < 1) width = 1;
   if(width > 255) width = 255;
   rp->PenWidth = rp->PenHeight = (WORD)width;
}

/* A round dot w pixels across, centred on (x, y) */
static void thick_dot(struct RastPort *rp, int x, int y, int w, int pen)
{
   int i, j, lo = (w - 1) / 2;
   double c = (w - 1) / 2.0, r2 = w * w / 4.0;
   for(j = 0; j < w; j++)
      for(i = 0; i < w; i++)
         if((i - c) * (i - c) + (j - c) * (j - c) <= r2)
            shim_rp_pixel(rp, x - lo + i, y - lo + j, SHIM_OP_PEN, pen);
}

/* A line w pixels wide: at each step along it, a span across the main
 * direction long enough to make it w wide square to the line, in the
 * line pattern's pen for that step; round ends, so that lines joined end
 * to end have no notches */
static void thick_line(struct RastPort *rp, int x0, int y0, int x1, int y1,
                       int w)
{
   int dx = abs(x1 - x0), dy = abs(y1 - y0);
   int sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1;
   int err = dx - dy, e2, k, pen, i, len, lo, steps = dx > dy ? dx : dy;
   double d = sqrt((double)dx * dx + (double)dy * dy);

   len = steps ? (int)(w * d / steps + 0.5) : w;
   if(len < 1) len = 1;
   lo = (len - 1) / 2;
   for(k = 0;; k++)
   {
      pen = (UBYTE)rp->FgPen;
      if(pattern_pen(rp, k, SHIM_OP_PEN, &pen))
      {
         if(k == 0 || (x0 == x1 && y0 == y1))
            thick_dot(rp, x0, y0, w, pen);
         for(i = 0; i < len; i++)
            if(dx >= dy) shim_rp_pixel(rp, x0, y0 - lo + i, SHIM_OP_PEN, pen);
            else         shim_rp_pixel(rp, x0 - lo + i, y0, SHIM_OP_PEN, pen);
      }
      if(x0 == x1 && y0 == y1) break;
      e2 = 2 * err;
      if(e2 >= -dy) { err -= dy; x0 += sx; }
      if(e2 <= dx)  { err += dx; y0 += sy; }
   }
}

void Draw(struct RastPort *rp, LONG x, LONG y)
{
   const struct ShimFine *f = shim_fine_rp(rp);
   int op = (rp->DrawMode & COMPLEMENT) ? SHIM_OP_XOR : SHIM_OP_PEN;
   int x0 = rp->cp_x, y0 = rp->cp_y, x1 = (int)x, y1 = (int)y;
   int dx = abs(x1 - x0), dy = abs(y1 - y0);
   /* wide (SetLineWidth()); complement lines stay thin, as drawing one
      twice must take it away */
   if(rp->PenWidth > 1 && op != SHIM_OP_XOR)
      thick_line(rp, x0, y0, x1, y1, rp->PenWidth);
   else if(f && (f->fx > 1 || f->fy > 1))
      fine_line(rp, f, x0, y0, x1, y1, op, (UBYTE)rp->FgPen);
   else if(rp->LinePtrn == 0xFFFF)
      shim_rp_line(rp, x0, y0, x1, y1, op, (UBYTE)rp->FgPen);
   else
   {
      int sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1;
      int err = dx - dy, e2, k, pen;
      for(k = 0;; k++)
      {
         pen = (UBYTE)rp->FgPen;
         if(pattern_pen(rp, k, op, &pen)) shim_rp_pixel(rp, x0, y0, op, pen);
         if(x0 == x1 && y0 == y1) break;
         e2 = 2 * err;
         if(e2 >= -dy) { err -= dy; x0 += sx; }
         if(e2 <= dx)  { err += dx; y0 += sy; }
      }
   }
   /* the pattern goes on from here in the next Draw() (in a host-pixel
      window, each bit for pattern_scale() pixels) */
   {
      struct ShimLayer *l = (struct ShimLayer *)rp->Layer;
      int ps = pattern_scale(rp), n = (dx > dy ? dx : dy) + 1;
      if(ps > 1)
      {
         n += l->patsub;
         l->patsub = n % ps;
         n /= ps;
      }
      rp->linpatcnt = (BYTE)(((rp->linpatcnt - n) % 16 + 16) % 16);
   }
   rp->cp_x = (WORD)x;
   rp->cp_y = (WORD)y;
}

/* In the RastPort's font (SetFont(): shim_fonts.c): an installed font,
 * or the built-in one at the font's size */
LONG Text(struct RastPort *rp, CONST_STRPTR string, ULONG count)
{
   int ch   = rp->TxHeight ? rp->TxHeight : SHIM_FONT_H;
   int cw   = rp->TxWidth  ? rp->TxWidth  : SHIM_FONT_W;
   int base = rp->TxHeight ? rp->TxBaseline : SHIM_FONT_BASELINE;
   int w    = shim_font_text(rp, rp->cp_x, rp->cp_y, string, (int)count,
                             (UBYTE)rp->FgPen, (UBYTE)rp->BgPen,
                             rp->DrawMode);
   if(w >= 0)
   {
      rp->cp_x = (WORD)(rp->cp_x + w);
      return(0);
   }
   shim_rp_text_sized(rp, rp->cp_x, rp->cp_y - base, string, (int)count,
                      (UBYTE)rp->FgPen, (UBYTE)rp->BgPen, rp->DrawMode,
                      cw, ch);
   rp->cp_x = (WORD)(rp->cp_x + (int)count * cw);
   return(0);
}

/* WritePixel: the A pen (JAM1/JAM2), or complement in COMPLEMENT mode */
LONG WritePixel(struct RastPort *rp, LONG x, LONG y)
{
   if(!rp || shim_rp_read(rp, (int)x, (int)y) < 0) return(-1);
   shim_rp_pixel(rp, (int)x, (int)y,
                 (rp->DrawMode & COMPLEMENT) ? SHIM_OP_XOR : SHIM_OP_PEN,
                 (UBYTE)rp->FgPen);
   return(0);
}

LONG ReadPixel(struct RastPort *rp, LONG x, LONG y)
{
   return(rp ? shim_rp_read(rp, (int)x, (int)y) : -1);
}

/* In the area pattern, if any (SetAfPt: fill_pixel() above) */
void RectFill(struct RastPort *rp, LONG xMin, LONG yMin, LONG xMax, LONG yMax)
{
   fill_rect(rp, (int)xMin, (int)yMin, (int)xMax, (int)yMax);
}

void InitRastPort(struct RastPort *rp)
{
   memset(rp, 0, sizeof(*rp));
   rp->Mask       = 0xFF;
   rp->FgPen      = -1;
   rp->AOlPen     = -1;
   rp->DrawMode   = JAM2;
   rp->LinePtrn   = 0xFFFF;
   rp->TxHeight   = SHIM_FONT_H;
   rp->TxWidth    = SHIM_FONT_W;
   rp->TxBaseline = SHIM_FONT_BASELINE;
}

void SetRast(struct RastPort *rp, ULONG pen)
{
   int p;
   if(rp->Layer)
   {
      struct Rectangle *b = &rp->Layer->bounds;
      shim_rp_rect(rp, 0, 0, b->MaxX - b->MinX, b->MaxY - b->MinY,
                   SHIM_OP_PEN, (int)pen);
      return;
   }
   if(!rp->BitMap) return;
   for(p = 0; p < rp->BitMap->Depth && p < 8; p++)
      if(rp->BitMap->Planes[p] && (rp->Mask & (1 << p)))
         memset(rp->BitMap->Planes[p], (pen & (1u << p)) ? 0xFF : 0,
                (size_t)rp->BitMap->BytesPerRow * rp->BitMap->Rows);
   {
      struct ShimFine *f;
      for(f = fines; f; f = f->next)
         if(f->bm == rp->BitMap) memset(f->cell, 0, (size_t)f->w * f->h);
   }
   shim_gfx_dirty = 1;
}

/* A new copper list: the display shows the ViewPort's bitmap now. */
LONG MrgCop(struct View *view)
{
   (void)view;
   shim_display_frame();
   return(0);
}

/* ---------------------------------------------------------------- */
/* Colours: 8 bits per gun, kept as in V39 graphics.library: the high */
/* nibbles in ColorTable (0x0RGB, what GetRGB4() returns) and the low */
/* nibbles in LowColorBits. SetRGB4() doubles each nibble (0xF ->     */
/* 0xFF), as AGA graphics.library does.                                */
/* ---------------------------------------------------------------- */
ULONG shim_cm_rgb24(const struct ColorMap *cm, int i)
{
   const UWORD *hi = cm->ColorTable;
   const UWORD *lo = cm->LowColorBits ? cm->LowColorBits : cm->ColorTable;
   UWORD h, l;
   if(!hi || i < 0 || i >= cm->Count) return(0);
   h = hi[i];
   l = lo[i];
   return((ULONG)(((h >> 8) & 15) << 4 | ((l >> 8) & 15)) << 16 |
          (ULONG)(((h >> 4) & 15) << 4 | ((l >> 4) & 15)) << 8 |
          (ULONG)((h & 15) << 4 | (l & 15)));
}

static void set_rgb8(struct ViewPort *vp, ULONG n, unsigned r, unsigned g,
                     unsigned b)
{
   struct ColorMap *cm = vp ? vp->ColorMap : NULL;
   if(!cm || !cm->ColorTable || n >= cm->Count) return;
   ((UWORD *)cm->ColorTable)[n] =
      (UWORD)(((r >> 4) & 15) << 8 | ((g >> 4) & 15) << 4 | ((b >> 4) & 15));
   if(cm->LowColorBits)
      ((UWORD *)cm->LowColorBits)[n] =
         (UWORD)((r & 15) << 8 | (g & 15) << 4 | (b & 15));
   shim_gfx_dirty = 1;
}

void SetRGB4(struct ViewPort *vp, LONG index, ULONG red, ULONG green,
             ULONG blue)
{
   if(index < 0) return;
   set_rgb8(vp, (ULONG)index, (unsigned)(red & 15) * 0x11,
            (unsigned)(green & 15) * 0x11, (unsigned)(blue & 15) * 0x11);
}

ULONG GetRGB4(struct ColorMap *colorMap, LONG entry)
{
   if(!colorMap || !colorMap->ColorTable || entry < 0 ||
      entry >= colorMap->Count)
      return((ULONG)-1);
   return(((UWORD *)colorMap->ColorTable)[entry]);
}

void LoadRGB4(struct ViewPort *vp, UWORD *colors, LONG count)
{
   LONG i;
   for(i = 0; i < count; i++)
      SetRGB4(vp, i, (colors[i] >> 8) & 15, (colors[i] >> 4) & 15,
              colors[i] & 15);
}

void SetRGB32(struct ViewPort *vp, ULONG n, ULONG r, ULONG g, ULONG b)
{
   set_rgb8(vp, n, (unsigned)(r >> 24), (unsigned)(g >> 24),
            (unsigned)(b >> 24));
}

void LoadRGB32(struct ViewPort *vp, ULONG *table)
{
   ULONG count;
   if(!table) return;
   while((count = table[0] >> 16) != 0)
   {
      ULONG first = table[0] & 0xFFFF, k;
      table++;
      for(k = 0; k < count; k++, table += 3)
         SetRGB32(vp, first + k, table[0], table[1], table[2]);
   }
}

void GetRGB32(struct ColorMap *cm, ULONG firstcolor, ULONG ncolors,
              ULONG *table)
{
   ULONG k;
   if(!cm || !table) return;
   for(k = 0; k < ncolors; k++)
   {
      ULONG c = shim_cm_rgb24(cm, (int)(firstcolor + k));
      table[3 * k]     = ((c >> 16) & 0xFF) * 0x01010101u;
      table[3 * k + 1] = ((c >> 8) & 0xFF) * 0x01010101u;
      table[3 * k + 2] = (c & 0xFF) * 0x01010101u;
   }
}

/* ---------------------------------------------------------------- */
/* Bitmaps                                                           */
/* ---------------------------------------------------------------- */
void InitBitMap(struct BitMap *bitMap, LONG depth, LONG width, LONG height)
{
   memset(bitMap, 0, sizeof(*bitMap));
   bitMap->BytesPerRow = (UWORD)(((width + 15) >> 4) << 1);
   bitMap->Rows        = (UWORD)height;
   bitMap->Depth       = (UBYTE)depth;
}

PLANEPTR AllocRaster(ULONG width, ULONG height)
{
   size_t size = (size_t)((width + 15) >> 4) * 2 * height;
   return(size ? (PLANEPTR)calloc(1, size) : NULL);
}

void FreeRaster(PLANEPTR p, ULONG width, ULONG height)
{
   (void)width; (void)height;
   free(p);
}

/* Blit with a minterm: for each plane in mask, D = f(B=source, C=dest)
 * where bit (4 + 2B + C) of the minterm gives the result (A is the
 * all-ones mask). 0xC0/0xCC copy, 0x30/0x33 copy inverted, 0x50 inverts
 * the destination, 0x60 xors, 0x00 clears. */
LONG BltBitMap(struct BitMap *srcBitMap, LONG xSrc, LONG ySrc,
               struct BitMap *destBitMap, LONG xDest, LONG yDest,
               LONG xSize, LONG ySize, ULONG minterm, ULONG mask,
               PLANEPTR tempA)
{
   struct BitMap tmp, *src = srcBitMap;
   int   i, j, p, planes = 0;
   (void)tempA;

   if(!srcBitMap || !destBitMap || xSize <= 0 || ySize <= 0) return(0);
   if(srcBitMap == destBitMap)                  /* may overlap: copy */
   {
      if(!shim_bm_alloc(&tmp, srcBitMap->Depth, (int)xSize, (int)ySize))
         return(0);
      shim_bm_copy(srcBitMap, (int)xSrc, (int)ySrc, &tmp, 0, 0,
                   (int)xSize, (int)ySize);
      src = &tmp; xSrc = ySrc = 0;
   }
   for(p = 0; p < destBitMap->Depth && p < 8; p++)
   {
      if(!(mask & (1u << p)) || !destBitMap->Planes[p]) continue;
      planes++;
      for(j = 0; j < ySize; j++)
         for(i = 0; i < xSize; i++)
         {
            int sx = (int)xSrc + i, sy = (int)ySrc + j;
            int dx = (int)xDest + i, dy = (int)yDest + j;
            size_t doff;
            UBYTE  dbit;
            int    b = 0, c, d;
            if(dx < 0 || dy < 0 || dx >= shim_bm_width(destBitMap) ||
               dy >= destBitMap->Rows) continue;
            if(sx >= 0 && sy >= 0 && sx < shim_bm_width(src) &&
               sy < src->Rows && p < src->Depth && src->Planes[p])
               b = (src->Planes[p][(size_t)sy * src->BytesPerRow + (sx >> 3)]
                    >> (7 - (sx & 7))) & 1;
            doff = (size_t)dy * destBitMap->BytesPerRow + (size_t)(dx >> 3);
            dbit = (UBYTE)(0x80 >> (dx & 7));
            c = (destBitMap->Planes[p][doff] & dbit) != 0;
            d = (int)(minterm >> (4 + 2 * b + c)) & 1;
            if(d) destBitMap->Planes[p][doff] |= dbit;
            else  destBitMap->Planes[p][doff] &= (UBYTE)~dbit;
         }
   }
   if(planes && fines)
      for(j = 0; j < ySize; j++)
         for(i = 0; i < xSize; i++)
            fine_coarsen(destBitMap, (int)xDest + i, (int)yDest + j);
   if(src == &tmp) shim_bm_free(&tmp);
   shim_gfx_dirty = 1;
   return(planes);
}

void BltBitMapRastPort(struct BitMap *srcBitMap, LONG xSrc, LONG ySrc,
                       struct RastPort *destRP, LONG xDest, LONG yDest,
                       LONG xSize, LONG ySize, ULONG minterm)
{
   struct BitMap tmp, *src = srcBitMap;
   int i, j, p;

   if(!srcBitMap || !destRP || xSize <= 0 || ySize <= 0) return;
   if(srcBitMap == destRP->BitMap)             /* may overlap: copy */
   {
      if(!shim_bm_alloc(&tmp, srcBitMap->Depth, (int)xSize, (int)ySize))
         return;
      shim_bm_copy(srcBitMap, (int)xSrc, (int)ySrc, &tmp, 0, 0,
                   (int)xSize, (int)ySize);
      src = &tmp; xSrc = ySrc = 0;
   }
   for(j = 0; j < ySize; j++)
      for(i = 0; i < xSize; i++)
      {
         int sx = (int)xSrc + i, sy = (int)ySrc + j;
         int dx = (int)xDest + i, dy = (int)yDest + j;
         int c = shim_rp_read(destRP, dx, dy), b = 0, d = 0;
         if(c < 0) continue;                       /* outside the layer */
         if(sx >= 0 && sy >= 0 && sx < shim_bm_width(src) && sy < src->Rows)
            b = shim_bm_get(src, sx, sy);
         for(p = 0; p < 8; p++)
            d |= (int)((minterm >> (4 + 2 * ((b >> p) & 1) + ((c >> p) & 1)))
                       & 1) << p;
         shim_rp_pixel(destRP, dx, dy, SHIM_OP_PEN, d);   /* honours Mask */
      }
   if(src == &tmp) shim_bm_free(&tmp);
}

/* ---------------------------------------------------------------- */
/* Area fills                                                        */
/* ---------------------------------------------------------------- */
/* As on the Amiga, AreaMove/AreaDraw/AreaEllipse store vertices in the
 * AreaInfo's table (an ellipse takes two: centre, then radii) and
 * AreaEnd fills them all at once, even-odd: where shapes overlap an odd
 * number of times is filled. Each polygon is closed and, as on the
 * Amiga, its boundary pixels are filled too. The fill is in the area
 * pattern (SetAfPt), or solid in FgPen (COMPLEMENT: XOR, without the
 * boundary); AOlPen outlines are not drawn. */
#define AREA_MOVE    0
#define AREA_DRAW    1
#define AREA_ELLIPSE 2

void InitArea(struct AreaInfo *ai, APTR buffer, LONG maxVectors)
{
   memset(ai, 0, sizeof(*ai));
   ai->VctrTbl = ai->VctrPtr = (WORD *)buffer;
   ai->FlagTbl = ai->FlagPtr = (BYTE *)buffer + 4 * maxVectors;
   ai->MaxCount = (WORD)maxVectors;
}

struct TmpRas *InitTmpRas(struct TmpRas *tr, PLANEPTR buffer, LONG size)
{
   tr->RasPtr = (BYTE *)buffer;
   tr->Size   = size;
   return(tr);
}

static LONG area_add(struct RastPort *rp, LONG x, LONG y, int flag)
{
   struct AreaInfo *ai = rp ? rp->AreaInfo : NULL;
   if(!ai || ai->Count >= ai->MaxCount) return(-1);
   ai->VctrTbl[2 * ai->Count]     = (WORD)x;
   ai->VctrTbl[2 * ai->Count + 1] = (WORD)y;
   ai->FlagTbl[ai->Count]         = (BYTE)flag;
   ai->Count++;
   ai->VctrPtr = ai->VctrTbl + 2 * ai->Count;
   ai->FlagPtr = ai->FlagTbl + ai->Count;
   return(0);
}

LONG AreaMove(struct RastPort *rp, LONG x, LONG y)
{
   if(area_add(rp, x, y, AREA_MOVE)) return(-1);
   rp->AreaInfo->FirstX = (WORD)x;
   rp->AreaInfo->FirstY = (WORD)y;
   return(0);
}

LONG AreaDraw(struct RastPort *rp, LONG x, LONG y)
{
   struct AreaInfo *ai = rp ? rp->AreaInfo : NULL;
   if(ai && ai->Count == 0) return(AreaMove(rp, x, y));
   return(area_add(rp, x, y, AREA_DRAW));
}

LONG AreaEllipse(struct RastPort *rp, LONG cx, LONG cy, LONG a, LONG b)
{
   struct AreaInfo *ai = rp ? rp->AreaInfo : NULL;
   if(!ai || ai->Count + 2 > ai->MaxCount) return(-1);
   area_add(rp, cx, cy, AREA_ELLIPSE);
   area_add(rp, a, b, AREA_ELLIPSE);
   return(0);
}

static int cmp_int(const void *a, const void *b)
{
   int x = *(const int *)a, y = *(const int *)b;
   return((x > y) - (x < y));
}

/* The toggles row y gets from one polygon (vertices v[0..n-1], closed):
 * the x crossings at the row's centre, sorted and paired into [xa, xb]
 * runs, each giving toggles at xa and xb + 1. */
static int poly_toggles(const WORD *v, int n, int y, int *t, int max)
{
   int  xs[256], k = 0, i, m = 0;
   double yc = y + 0.5;
   for(i = 0; i < n; i++)
   {
      double x0 = v[2 * i], y0 = v[2 * i + 1];
      double x1 = v[2 * ((i + 1) % n)], y1 = v[2 * ((i + 1) % n) + 1];
      if((y0 <= yc) == (y1 <= yc) || k >= 256) continue;
      xs[k++] = (int)floor(x0 + (yc - y0) * (x1 - x0) / (y1 - y0) + 0.5);
   }
   qsort(xs, (size_t)k, sizeof(int), cmp_int);
   for(i = 0; i + 1 < k && m + 2 <= max; i += 2)
   {
      t[m++] = xs[i];
      t[m++] = xs[i + 1] + 1;
   }
   return(m);
}

LONG AreaEnd(struct RastPort *rp)
{
   struct AreaInfo *ai = rp ? rp->AreaInfo : NULL;
   int   miny = 0x7FFF, maxy = -0x8000, y, i, n, op;
   int  *t;
   size_t tmax;

   if(!ai) return(-1);
   if(!rp->TmpRas) { ai->Count = 0; return(-1); }  /* as on the Amiga */
   n = ai->Count;
   for(i = 0; i < n; i++)
   {
      int y0 = ai->VctrTbl[2 * i + 1], y1 = y0;
      if(ai->FlagTbl[i] == AREA_ELLIPSE)
      {
         int b = ai->VctrTbl[2 * i + 3];
         y0 -= b; y1 += b; i++;
      }
      if(y0 < miny) miny = y0;
      if(y1 > maxy) maxy = y1;
   }
   tmax = (size_t)n * 2 + 2;
   if(n == 0 || !(t = malloc(tmax * sizeof(int)))) { ai->Count = 0; return(0); }
   op = (rp->DrawMode & COMPLEMENT) ? SHIM_OP_XOR : SHIM_OP_PEN;

   for(y = miny; y <= maxy; y++)
   {
      int m = 0, start = -1;
      for(i = 0; i < n; )
      {
         if(ai->FlagTbl[i] == AREA_ELLIPSE && i + 1 < n)
         {
            int cx = ai->VctrTbl[2 * i], cy = ai->VctrTbl[2 * i + 1];
            int a  = ai->VctrTbl[2 * i + 2], b = ai->VctrTbl[2 * i + 3];
            int dy = y - cy;
            if(a >= 0 && b > 0 && dy >= -b && dy <= b && m + 2 <= (int)tmax)
            {
               double f = 1.0 - ((double)dy * dy) / ((double)b * b);
               int w = (int)floor(a * sqrt(f < 0 ? 0 : f) + 0.5);
               t[m++] = cx - w;
               t[m++] = cx + w + 1;
            }
            else if(b == 0 && dy == 0 && m + 2 <= (int)tmax)
            {
               t[m++] = cx - a;
               t[m++] = cx + a + 1;
            }
            i += 2;
         }
         else
         {
            int j = i + 1;
            while(j < n && ai->FlagTbl[j] == AREA_DRAW) j++;
            if(j - i >= 2)
               m += poly_toggles(ai->VctrTbl + 2 * i, j - i, y,
                                 t + m, (int)tmax - m);
            i = j;
         }
      }
      qsort(t, (size_t)m, sizeof(int), cmp_int);
      for(i = 0; i < m; i++)
      {
         if(start < 0) start = t[i];
         else
         {
            if(t[i] > start)
               fill_rect(rp, start, y, t[i] - 1, y);
            start = -1;
         }
      }
   }
   free(t);
   /* The Amiga's fill covers its boundary: draw each polygon's edges
    * too, in the pattern (not when complementing, which would undo them) */
   if(op == SHIM_OP_PEN)
      for(i = 0; i < n; )
      {
         if(ai->FlagTbl[i] == AREA_ELLIPSE) { i += 2; continue; }
         {
            int j = i + 1, k;
            while(j < n && ai->FlagTbl[j] == AREA_DRAW) j++;
            for(k = i; k < j; k++)
            {
               int k2 = k + 1 < j ? k + 1 : i;
               if(rp->AreaPtrn)
                  fill_line(rp, ai->VctrTbl[2 * k], ai->VctrTbl[2 * k + 1],
                            ai->VctrTbl[2 * k2], ai->VctrTbl[2 * k2 + 1]);
               else
                  shim_rp_line(rp, ai->VctrTbl[2 * k], ai->VctrTbl[2 * k + 1],
                               ai->VctrTbl[2 * k2], ai->VctrTbl[2 * k2 + 1],
                               op, (UBYTE)rp->FgPen);
            }
            i = j;
         }
      }
   ai->Count   = 0;
   ai->VctrPtr = ai->VctrTbl;
   ai->FlagPtr = ai->FlagTbl;
   return(0);
}

/* The width in pixels Text() would draw: in an installed font, the sum
 * of the characters' widths; in the built-in one, TxWidth each. */
WORD TextLength(struct RastPort *rp, CONST_STRPTR string, ULONG count)
{
   int w = shim_font_length(rp, (const char *)string, (int)count);
   if(w >= 0) return((WORD)w);
   w = rp && rp->TxWidth ? rp->TxWidth : SHIM_FONT_W;
   return((WORD)(count * (ULONG)w));
}
