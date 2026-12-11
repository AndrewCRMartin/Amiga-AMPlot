/* SDL2 display and input for the AmigaOS shim.
 *
 * Each open Intuition screen gets an SDL window. Presenting a frame
 * converts the bitmap the screen's ViewPort shows (RasInfo->BitMap, which
 * double buffering switches) through the screen's 12-bit palette into a
 * streaming texture. The picture keeps the Amiga display aspect: a hires
 * pixel is one unit wide, a lores pixel two; an interlaced line is one
 * unit high, a non-interlaced line two.
 *
 * Host events become Intuition input (shim_input_*). They are handled
 * while the program's task is in exec Wait() (the wait hook), when it
 * polls an empty port with GetMsg(), and at each display buffer swap
 * (MrgCop), so busy loops such as MoG's continuous rotation still see
 * the mouse.
 *
 * Environment
 *   AMIGA_SCALE         window size multiplier (default 1; the window
 *                       can also be resized)
 *   AMIGA_FINE          at a scale of 2 or more, the width of Draw()'s
 *                       lines in window pixels (default 1, 2 from 4x;
 *                       0 = draw them as on the Amiga, scaled up)
 *   AMIGA_FPS           pace of buffer swaps (default 50; 0 = unpaced)
 *   AMIGA_EVENT_SCRIPT  file of scripted input, for testing (below)
 *
 * Event script: one command per line, '#' starts a comment. Coordinates
 * are screen pixels of the front screen. A command runs only after the
 * previous one has finished.
 *   idle                 wait until the program waits for input
 *   wait <ms>            let that much time pass
 *   move <x> <y>         move the pointer
 *   down|up <x> <y>      left button   (rdown/rup: right button)
 *   click <x> <y>        move, left down, left up
 *   menu <x1> <y1> <x2> <y2>   right down at 1, move to 2, right up
 *   type <text>          type the rest of the line
 *   key <name>           return, escape, backspace, delete, tab, left,
 *                        right, up, down, or amiga-<c> (Amiga-key + c)
 *   dump <file.ppm>      write the front screen's picture
 *   dumpfine <file.ppm>  the same as shown in its window: at the window's
 *                        scale, with fine lines (AMIGA_FINE)
 *   quit [status]        exit the program */
#include <SDL.h>
#include <ctype.h>
#include <errno.h>
#include <time.h>
#include "shim_backend.h"
#include "shim_internal.h"
#include <amiga_host.h>                 /* HOSTPOINTER_* */

static BOOL   sdl_up = FALSE, sdl_failed = FALSE;
static Uint32 wake_event = (Uint32)-1;

struct Display {
   SDL_Window   *win;
   SDL_Renderer *ren;
   SDL_Texture  *tex;
   Uint32       *pixels;          /* tw * th ARGB                 */
   Uint32       *plain;           /* width * height ARGB, with fine */
   int           width, height;   /* screen pixels                */
   int           fx, fy;          /* texture pixels per screen px */
   int           tw, th;          /* texture size                 */
   SDL_Rect      dest;            /* picture rectangle, output px */
   float         out_per_win;     /* output px per window px      */
   int           smooth;          /* texture scaled linearly       */
   SDL_Cursor   *cursor;
   int           presented;       /* something has been shown     */
};

/* ================================================================ */
/* Backend start and stop                                            */
/* ================================================================ */
static void wait_hook(void);
static void wake_hook(void);
static void poll_hook(void);

BOOL shim_backend_init(void)
{
   if(sdl_up) return(TRUE);
   if(sdl_failed) return(FALSE);
   SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "nearest");
   SDL_SetHint(SDL_HINT_NO_SIGNAL_HANDLERS, "1");
   SDL_SetHint(SDL_HINT_VIDEO_ALLOW_SCREENSAVER, "1");
   if(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS) != 0)
   {
      fprintf(stderr, "amigashim: cannot start SDL video: %s\n",
              SDL_GetError());
      sdl_failed = TRUE;
      return(FALSE);
   }
   wake_event = SDL_RegisterEvents(1);
   SDL_StartTextInput();
   shim_exec_set_wait_hook(wait_hook, wake_hook);
   shim_exec_set_poll_hook(poll_hook);
   sdl_up = TRUE;
   atexit(shim_backend_quit);
   return(TRUE);
}

void shim_backend_quit(void)
{
   if(!sdl_up) return;
   sdl_up = FALSE;
   shim_exec_set_wait_hook(NULL, NULL);
   shim_exec_set_poll_hook(NULL);
   SDL_Quit();
}

BOOL shim_display_available(void)
{
   return(shim_backend_init());
}

/* ================================================================ */
/* Screen windows                                                    */
/* ================================================================ */
static int env_int(const char *name, int def, int lo, int hi)
{
   const char *v = getenv(name);
   char *end;
   long  n;
   if(!v || !*v) return(def);
   errno = 0;
   n = strtol(v, &end, 10);
   if(errno || *end || n < lo || n > hi)
   {
      fprintf(stderr, "amigashim: ignoring %s=%s (want %d..%d)\n", name, v,
              lo, hi);
      return(def);
   }
   return((int)n);
}

/* The default window size multiplier for screens opened from now on, for
 * a program that picks its own (MoG for a large mog.def DISPLAY: see
 * linux/mog/mog_display.c); AMIGA_SCALE, when set, wins. */
static int default_scale = 1;

void shim_display_set_scale(int scale)
{
   default_scale = scale < 1 ? 1 : scale > 16 ? 16 : scale;
}

/* Fine lines (struct ShimFine): a screen shown 2 or more times larger
 * gets a fine picture for Draw()'s lines, unless AMIGA_FINE=0; AMIGA_FINE=n
 * sets their width in window pixels (default 1, 2 from 4 times up).
 * Not for HAM screens, whose pixels depend on their neighbours. */
static int fine_width(struct ShimScreen *s, int scale)
{
   int k = scale * (s->xunit < s->yunit ? s->xunit : s->yunit);
   if(scale < 2 || (s->screen.ViewPort.Modes & HAM)) return(0);
   return(env_int("AMIGA_FINE", 1 + (k - 1) / 3, 0, 16));
}

BOOL shim_display_open(struct ShimScreen *s)
{
   struct Display *d;
   int scale = env_int("AMIGA_SCALE", default_scale, 1, 16);
   int w = s->screen.Width, h = s->screen.Height;
   int fw = fine_width(s, scale);

   if(!shim_backend_init()) return(FALSE);
   if(!(d = calloc(1, sizeof(*d)))) return(FALSE);
   d->width = w; d->height = h;
   d->fx = d->fy = 1;
   d->out_per_win = 1.0f;
   {
      /* A large screen (e.g. a big mog.def DISPLAY) opens shrunk, same
       * shape, to fit the desktop; the picture is scaled to the window */
      int ww = w * s->xunit * scale, wh = h * s->yunit * scale;
      SDL_Rect r;
      if(SDL_GetDisplayUsableBounds(0, &r) == 0 && r.w > 0 && r.h > 0 &&
         (ww > r.w || wh > r.h))
      {
         double k = (double)r.w / ww < (double)r.h / wh ? (double)r.w / ww
                                                        : (double)r.h / wh;
         ww = (int)(ww * k);
         wh = (int)(wh * k);
         if(ww < 1) ww = 1;
         if(wh < 1) wh = 1;
      }
      d->win = SDL_CreateWindow(s->screen.DefaultTitle ?
                                (const char *)s->screen.DefaultTitle : "Amiga",
                                SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED,
                                ww, wh,
                                SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI);
   }
   if(d->win)
   {
      d->ren = SDL_CreateRenderer(d->win, -1, SDL_RENDERER_PRESENTVSYNC);
      if(!d->ren) d->ren = SDL_CreateRenderer(d->win, -1, 0);
      if(!d->ren) d->ren = SDL_CreateRenderer(d->win, -1,
                                              SDL_RENDERER_SOFTWARE);
   }
   if(d->ren && fw)
   {
      /* The texture has the fine picture's pixels, if it can */
      d->fx = scale * s->xunit;
      d->fy = scale * s->yunit;
      d->tex = SDL_CreateTexture(d->ren, SDL_PIXELFORMAT_ARGB8888,
                                 SDL_TEXTUREACCESS_STREAMING,
                                 w * d->fx, h * d->fy);
      d->plain = calloc((size_t)w * h, sizeof(Uint32));
      if(!d->tex || !d->plain ||
         !shim_fine_attach(&s->screen.BitMap, d->fx, d->fy, fw))
      {
         if(d->tex) SDL_DestroyTexture(d->tex);
         free(d->plain);
         d->tex = NULL; d->plain = NULL;
         d->fx = d->fy = 1;
      }
   }
   if(d->ren && !d->tex)
      d->tex = SDL_CreateTexture(d->ren, SDL_PIXELFORMAT_ARGB8888,
                                 SDL_TEXTUREACCESS_STREAMING, w, h);
   d->tw = w * d->fx;
   d->th = h * d->fy;
   d->pixels = calloc((size_t)d->tw * d->th, sizeof(Uint32));
   if(!d->pixels || !d->tex)
   {
      fprintf(stderr, "amigashim: cannot open a %dx%d display: %s\n", w, h,
              SDL_GetError());
      if(d->ren) SDL_DestroyRenderer(d->ren);
      if(d->win) SDL_DestroyWindow(d->win);
      shim_fine_detach(&s->screen.BitMap);
      free(d->pixels);
      free(d->plain);
      free(d);
      return(FALSE);
   }
   s->display = d;
   shim_gfx_dirty = 1;
   return(TRUE);
}

void shim_display_close(struct ShimScreen *s)
{
   struct Display *d = s->display;
   if(!d) return;
   if(d->cursor) { SDL_SetCursor(SDL_GetDefaultCursor());
                   SDL_FreeCursor(d->cursor); }
   SDL_DestroyTexture(d->tex);
   SDL_DestroyRenderer(d->ren);
   SDL_DestroyWindow(d->win);
   shim_fine_detach(&s->screen.BitMap);
   free(d->pixels);
   free(d->plain);
   free(d);
   s->display = NULL;
}

void shim_display_raise(struct ShimScreen *s)
{
   struct Display *d = s->display;
   if(d) SDL_RaiseWindow(d->win);
}

/* The screen whose SDL window has this id */
static struct ShimScreen *screen_of_window(Uint32 id)
{
   struct ShimScreen *s;
   for(s = shim_screens; s; s = s->next)
   {
      struct Display *d = s->display;
      if(d && SDL_GetWindowID(d->win) == id) return(s);
   }
   return(NULL);
}

/* ================================================================ */
/* Presenting                                                        */
/* ================================================================ */
/* One row of a HAM6 picture. Each pixel's top two bits say what its low
 * four do: 00 a colour register; 01, 10, 11 replace the blue, red or
 * green gun (4 bits) of the pixel to its left. A row starts from
 * colour 0. */
static void ham_row(struct BitMap *bm, int y, int w, const Uint32 *argb,
                    Uint32 *row)
{
   Uint32 c = argb[0];
   int    x, p;
   for(x = 0; x < w; x++)
   {
      size_t off = (size_t)y * bm->BytesPerRow + (size_t)(x >> 3);
      UBYTE  bit = (UBYTE)(0x80 >> (x & 7)), pen = 0;
      Uint32 v;
      for(p = 0; p < 6; p++)
         if(bm->Planes[p] && (bm->Planes[p][off] & bit)) pen |= (UBYTE)(1 << p);
      v = (Uint32)(pen & 0x0F) * 0x11u;
      switch(pen >> 4)
      {
      case 0: c = argb[pen & 0x0F];               break;
      case 1: c = (c & 0xFFFFFF00u) | v;          break;   /* blue  */
      case 2: c = (c & 0xFF00FFFFu) | (v << 16);  break;   /* red   */
      case 3: c = (c & 0xFFFF00FFu) | (v << 8);   break;   /* green */
      }
      row[x] = c;
   }
}

static void convert(struct ShimScreen *s, Uint32 *out)
{
   struct BitMap *bm = s->rasinfo.BitMap ? s->rasinfo.BitMap
                                         : &s->screen.BitMap;
   Uint32 argb[256];
   int    i, x, y, p;
   int    w = s->screen.Width, h = s->screen.Height;
   int    depth = bm->Depth > 8 ? 8 : bm->Depth;
   UWORD  modes = s->screen.ViewPort.Modes;
   /* HAM and Extra-Halfbrite are 6-plane modes (planes 5 and 6 change
    * the meaning of the other four or five) */
   int    ham = (modes & HAM) && depth == 6;
   int    ehb = (modes & EXTRA_HALFBRITE) && !ham && depth == 6;

   for(i = 0; i < 256; i++)
      argb[i] = 0xFF000000u | shim_cm_rgb24(&s->colormap,
                                            i % s->colormap.Count);
   if(ehb)          /* 32-63: 0-31 at half brightness, per 4-bit gun */
      for(i = 32; i < 64; i++)
         argb[i] = 0xFF000000u | ((argb[i - 32] >> 1) & 0x777777u);
   if(h > bm->Rows) h = bm->Rows;
   if(w > shim_bm_width(bm)) w = shim_bm_width(bm);
   for(y = 0; y < h; y++)
   {
      Uint32 *row = out + (size_t)y * s->screen.Width;
      for(x = 0; x < w; x += 8)
      {
         size_t off = (size_t)y * bm->BytesPerRow + (size_t)(x >> 3);
         UBYTE  pen[8] = {0, 0, 0, 0, 0, 0, 0, 0};
         for(p = 0; p < depth; p++)
         {
            UBYTE b;
            if(!bm->Planes[p]) continue;
            b = bm->Planes[p][off];
            if(!b) continue;
            for(i = 0; i < 8; i++)
               if(b & (0x80 >> i)) pen[i] |= (UBYTE)(1 << p);
         }
         if(ham) continue;
         for(i = 0; i < 8 && x + i < w; i++) row[x + i] = argb[pen[i]];
      }
      if(ham)
         ham_row(bm, y, w, argb, row);
   }
}

/* The texture's picture, fx by fy pixels for each screen pixel: from the
 * fine picture where it is shown, else the screen pixel's colour */
static void picture(struct ShimScreen *s, struct Display *d, Uint32 *out)
{
   struct BitMap   *bm = s->rasinfo.BitMap ? s->rasinfo.BitMap
                                           : &s->screen.BitMap;
   struct ShimFine *f;
   Uint32 argb[256];
   int    w = d->width, h = d->height, x, y, i, j;
   size_t TW = (size_t)d->tw;

   if(d->fx == 1 && d->fy == 1) { convert(s, out); return; }
   convert(s, d->plain);
   f = shim_fine_of(bm);
   if(f && (f->fx != d->fx || f->fy != d->fy || f->w < w || f->h < h))
      f = NULL;
   if(f)
   {
      for(i = 0; i < 256; i++)
         argb[i] = 0xFF000000u | shim_cm_rgb24(&s->colormap,
                                               i % s->colormap.Count);
      if((s->screen.ViewPort.Modes & EXTRA_HALFBRITE) && bm->Depth == 6)
         for(i = 32; i < 64; i++)
            argb[i] = 0xFF000000u | ((argb[i - 32] >> 1) & 0x777777u);
   }
   for(y = 0; y < h; y++)
      for(x = 0; x < w; x++)
      {
         Uint32 *o = out + (size_t)y * d->fy * TW + (size_t)x * d->fx;
         if(f && f->cell[(size_t)y * f->w + x])
         {
            const UBYTE *p = f->pix + (size_t)y * d->fy * f->w * d->fx +
                             (size_t)x * d->fx;
            size_t k = (size_t)(p - f->pix);
            for(j = 0; j < d->fy; j++, o += TW, p += (size_t)f->w * d->fx,
                                     k += (size_t)f->w * d->fx)
               for(i = 0; i < d->fx; i++)
                  o[i] = f->mix[k + i] ? shim_fine_blend(argb[p[i]],
                                                         argb[f->under[k + i]],
                                                         f->mix[k + i])
                                       : argb[p[i]];
         }
         else
         {
            Uint32 c = d->plain[(size_t)y * w + x];
            for(j = 0; j < d->fy; j++, o += TW)
               for(i = 0; i < d->fx; i++) o[i] = c;
         }
      }
}

void shim_display_present(struct ShimScreen *s)
{
   struct Display *d = s->display;
   int ow, oh, ww, wh, lw, lh;
   float k;

   if(!d) return;
   picture(s, d, d->pixels);
   SDL_UpdateTexture(d->tex, NULL, d->pixels, d->tw * (int)sizeof(Uint32));
   /* Fit the picture, keeping the Amiga aspect */
   SDL_GetRendererOutputSize(d->ren, &ow, &oh);
   SDL_GetWindowSize(d->win, &ww, &wh);
   d->out_per_win = ww > 0 ? (float)ow / (float)ww : 1.0f;
   lw = d->width * s->xunit;
   lh = d->height * s->yunit;
   k = (float)ow / lw < (float)oh / lh ? (float)ow / lw : (float)oh / lh;
   d->dest.w = (int)(lw * k);
   d->dest.h = (int)(lh * k);
   d->dest.x = (ow - d->dest.w) / 2;
   d->dest.y = (oh - d->dest.h) / 2;
   {
      /* Whole multiples of the screen's pixels stay sharp; in between
       * (a window shrunk to fit the desktop, or resized), nearest-pixel
       * scaling would make some rows and columns thicker than others and
       * small text uneven, so it is scaled smoothly instead */
      int smooth = d->dest.w % d->tw != 0 || d->dest.h % d->th != 0;
      if(smooth != d->smooth &&
         SDL_SetTextureScaleMode(d->tex, smooth ? SDL_ScaleModeLinear
                                                : SDL_ScaleModeNearest) == 0)
         d->smooth = smooth;
   }
   SDL_SetRenderDrawColor(d->ren, 0, 0, 0, 255);
   SDL_RenderClear(d->ren);
   SDL_RenderCopy(d->ren, d->tex, NULL, &d->dest);
   SDL_RenderPresent(d->ren);
   d->presented = 1;
}

static void present_all(void)
{
   struct ShimScreen *s;
   for(s = shim_screens; s; s = s->next) shim_display_present(s);
   shim_gfx_dirty = 0;
}

/* fine: at the texture's size (with fine lines), else the screen's */
static BOOL dump(const char *path, BOOL fine)
{
   struct ShimScreen *s = shim_front_screen();
   struct Display    *d = s ? s->display : NULL;
   Uint32 *pix;
   FILE   *fp;
   size_t  i, n;
   int     w, h;

   if(!s) return(FALSE);
   if(!d) fine = FALSE;
   w = fine ? d->tw : s->screen.Width;
   h = fine ? d->th : s->screen.Height;
   n = (size_t)w * h;
   if(!(pix = malloc(n * sizeof(*pix)))) return(FALSE);
   if(fine) picture(s, d, pix);
   else     convert(s, pix);
   if(!(fp = fopen(path, "wb"))) { free(pix); return(FALSE); }
   fprintf(fp, "P6\n%d %d\n255\n", w, h);
   for(i = 0; i < n; i++)
   {
      putc((int)(pix[i] >> 16) & 0xFF, fp);
      putc((int)(pix[i] >> 8) & 0xFF, fp);
      putc((int)pix[i] & 0xFF, fp);
   }
   free(pix);
   return(fclose(fp) == 0);
}

BOOL shim_display_dump(const char *path)
{
   return(dump(path, FALSE));
}

/* ================================================================ */
/* Pointer                                                           */
/* ================================================================ */
/* Sprite data: 2 header words, then per row plane 0 and plane 1 words,
 * then 2 trailer words. Colours are palette entries 17-19. A sprite
 * pixel is two display units wide and two high (a lores pixel on a
 * non-interlaced line). */
void shim_display_pointer(struct ShimScreen *s, UWORD *data, int height,
                          int width, int xoff, int yoff, int kind)
{
   struct Display *d = s ? s->display : NULL;
   SDL_Surface *surf;
   SDL_Cursor  *cur;
   int          k, x, y, i, j;
   float        unit;

   if(!d) return;
   if(kind)
   {
      /* the system's own */
      cur = SDL_CreateSystemCursor(kind == HOSTPOINTER_WAIT
                                   ? SDL_SYSTEM_CURSOR_WAIT
                                   : SDL_SYSTEM_CURSOR_CROSSHAIR);
      if(!cur) return;
      SDL_SetCursor(cur);
      if(d->cursor) SDL_FreeCursor(d->cursor);
      d->cursor = cur;
      return;
   }
   if(!data || height <= 0)
   {
      SDL_SetCursor(SDL_GetDefaultCursor());
      if(d->cursor) SDL_FreeCursor(d->cursor);
      d->cursor = NULL;
      return;
   }
   if(width > 16) width = 16;
   unit = d->dest.w > 0 ? (float)d->dest.w / (d->width * s->xunit) : 1.0f;
   unit /= d->out_per_win > 0 ? d->out_per_win : 1.0f;
   k = (int)(2 * unit + 0.5f);
   if(k < 1) k = 1;
   if(!(surf = SDL_CreateRGBSurfaceWithFormat(0, width * k, height * k, 32,
                                              SDL_PIXELFORMAT_ARGB8888)))
      return;
   SDL_LockSurface(surf);
   for(y = 0; y < height; y++)
      for(x = 0; x < width; x++)
      {
         UWORD p0 = data[2 + 2 * y], p1 = data[3 + 2 * y];
         int   c = ((p0 >> (15 - x)) & 1) | (((p1 >> (15 - x)) & 1) << 1);
         Uint32 v = 0;
         if(c)
            v = 0xFF000000u | (s->colormap.Count > 16 + c
                               ? shim_cm_rgb24(&s->colormap, 16 + c) : 0);
         for(j = 0; j < k; j++)
            for(i = 0; i < k; i++)
               ((Uint32 *)((Uint8 *)surf->pixels +
                           (size_t)(y * k + j) * surf->pitch))[x * k + i] = v;
      }
   SDL_UnlockSurface(surf);
   cur = SDL_CreateColorCursor(surf, -xoff * k, -yoff * k);
   SDL_FreeSurface(surf);
   if(!cur) return;
   SDL_SetCursor(cur);
   if(d->cursor) SDL_FreeCursor(d->cursor);
   d->cursor = cur;
}

/* ================================================================ */
/* Input                                                             */
/* ================================================================ */
static UWORD buttons_qual = 0;

static UWORD qualifiers(void)
{
   SDL_Keymod m = SDL_GetModState();
   UWORD q = buttons_qual;
   if(m & KMOD_LSHIFT) q |= IEQUALIFIER_LSHIFT;
   if(m & KMOD_RSHIFT) q |= IEQUALIFIER_RSHIFT;
   if(m & KMOD_CAPS)   q |= IEQUALIFIER_CAPSLOCK;
   if(m & KMOD_CTRL)   q |= IEQUALIFIER_CONTROL;
   if(m & KMOD_LALT)   q |= IEQUALIFIER_LALT;
   if(m & KMOD_RALT)   q |= IEQUALIFIER_RALT;
   if(m & KMOD_LGUI)   q |= IEQUALIFIER_LCOMMAND;
   if(m & KMOD_RGUI)   q |= IEQUALIFIER_RCOMMAND;
   return(q);
}

/* Window pixels -> screen pixels */
static BOOL to_screen(struct ShimScreen *s, int wx, int wy, int *x, int *y)
{
   struct Display *d = s->display;
   float ox, oy;
   if(!d || d->dest.w <= 0 || d->dest.h <= 0) return(FALSE);
   ox = wx * d->out_per_win - d->dest.x;
   oy = wy * d->out_per_win - d->dest.y;
   *x = (int)(ox * d->width / d->dest.w);
   *y = (int)(oy * d->height / d->dest.h);
   if(*x < 0) *x = 0;
   if(*y < 0) *y = 0;
   if(*x >= d->width)  *x = d->width - 1;
   if(*y >= d->height) *y = d->height - 1;
   return(TRUE);
}

/* Amiga raw key codes */
static int rawkey_of(SDL_Scancode sc)
{
   static const struct { SDL_Scancode sc; UBYTE raw; } map[] = {
      {SDL_SCANCODE_GRAVE, 0x00}, {SDL_SCANCODE_1, 0x01}, {SDL_SCANCODE_2, 0x02},
      {SDL_SCANCODE_3, 0x03}, {SDL_SCANCODE_4, 0x04}, {SDL_SCANCODE_5, 0x05},
      {SDL_SCANCODE_6, 0x06}, {SDL_SCANCODE_7, 0x07}, {SDL_SCANCODE_8, 0x08},
      {SDL_SCANCODE_9, 0x09}, {SDL_SCANCODE_0, 0x0A},
      {SDL_SCANCODE_MINUS, 0x0B}, {SDL_SCANCODE_EQUALS, 0x0C},
      {SDL_SCANCODE_BACKSLASH, 0x0D},
      {SDL_SCANCODE_Q, 0x10}, {SDL_SCANCODE_W, 0x11}, {SDL_SCANCODE_E, 0x12},
      {SDL_SCANCODE_R, 0x13}, {SDL_SCANCODE_T, 0x14}, {SDL_SCANCODE_Y, 0x15},
      {SDL_SCANCODE_U, 0x16}, {SDL_SCANCODE_I, 0x17}, {SDL_SCANCODE_O, 0x18},
      {SDL_SCANCODE_P, 0x19}, {SDL_SCANCODE_LEFTBRACKET, 0x1A},
      {SDL_SCANCODE_RIGHTBRACKET, 0x1B},
      {SDL_SCANCODE_A, 0x20}, {SDL_SCANCODE_S, 0x21}, {SDL_SCANCODE_D, 0x22},
      {SDL_SCANCODE_F, 0x23}, {SDL_SCANCODE_G, 0x24}, {SDL_SCANCODE_H, 0x25},
      {SDL_SCANCODE_J, 0x26}, {SDL_SCANCODE_K, 0x27}, {SDL_SCANCODE_L, 0x28},
      {SDL_SCANCODE_SEMICOLON, 0x29}, {SDL_SCANCODE_APOSTROPHE, 0x2A},
      {SDL_SCANCODE_NONUSHASH, 0x2B},
      {SDL_SCANCODE_NONUSBACKSLASH, 0x30},
      {SDL_SCANCODE_Z, 0x31}, {SDL_SCANCODE_X, 0x32}, {SDL_SCANCODE_C, 0x33},
      {SDL_SCANCODE_V, 0x34}, {SDL_SCANCODE_B, 0x35}, {SDL_SCANCODE_N, 0x36},
      {SDL_SCANCODE_M, 0x37}, {SDL_SCANCODE_COMMA, 0x38},
      {SDL_SCANCODE_PERIOD, 0x39}, {SDL_SCANCODE_SLASH, 0x3A},
      {SDL_SCANCODE_SPACE, 0x40}, {SDL_SCANCODE_BACKSPACE, 0x41},
      {SDL_SCANCODE_TAB, 0x42}, {SDL_SCANCODE_KP_ENTER, 0x43},
      {SDL_SCANCODE_RETURN, 0x44}, {SDL_SCANCODE_ESCAPE, 0x45},
      {SDL_SCANCODE_DELETE, 0x46}, {SDL_SCANCODE_KP_MINUS, 0x4A},
      {SDL_SCANCODE_UP, 0x4C}, {SDL_SCANCODE_DOWN, 0x4D},
      {SDL_SCANCODE_RIGHT, 0x4E}, {SDL_SCANCODE_LEFT, 0x4F},
      {SDL_SCANCODE_F1, 0x50}, {SDL_SCANCODE_F2, 0x51}, {SDL_SCANCODE_F3, 0x52},
      {SDL_SCANCODE_F4, 0x53}, {SDL_SCANCODE_F5, 0x54}, {SDL_SCANCODE_F6, 0x55},
      {SDL_SCANCODE_F7, 0x56}, {SDL_SCANCODE_F8, 0x57}, {SDL_SCANCODE_F9, 0x58},
      {SDL_SCANCODE_F10, 0x59}, {SDL_SCANCODE_F11, 0x5F},  /* Help */
      {SDL_SCANCODE_KP_0, 0x0F}, {SDL_SCANCODE_KP_1, 0x1D},
      {SDL_SCANCODE_KP_2, 0x1E}, {SDL_SCANCODE_KP_3, 0x1F},
      {SDL_SCANCODE_KP_4, 0x2D}, {SDL_SCANCODE_KP_5, 0x2E},
      {SDL_SCANCODE_KP_6, 0x2F}, {SDL_SCANCODE_KP_7, 0x3D},
      {SDL_SCANCODE_KP_8, 0x3E}, {SDL_SCANCODE_KP_9, 0x3F},
      {SDL_SCANCODE_KP_PERIOD, 0x3C}, {SDL_SCANCODE_KP_PLUS, 0x5E},
      {SDL_SCANCODE_KP_MULTIPLY, 0x5D}, {SDL_SCANCODE_KP_DIVIDE, 0x5C},
      {SDL_SCANCODE_LSHIFT, 0x60}, {SDL_SCANCODE_RSHIFT, 0x61},
      {SDL_SCANCODE_CAPSLOCK, 0x62}, {SDL_SCANCODE_LCTRL, 0x63},
      {SDL_SCANCODE_RCTRL, 0x63},
      {SDL_SCANCODE_LALT, 0x64}, {SDL_SCANCODE_RALT, 0x65},
      {SDL_SCANCODE_LGUI, 0x66}, {SDL_SCANCODE_RGUI, 0x67},
   };
   size_t i;
   for(i = 0; i < sizeof(map) / sizeof(map[0]); i++)
      if(map[i].sc == sc) return(map[i].raw);
   return(-1);
}

/* The character a key gives without help from the text input system
 * (control keys, or keys pressed with an Amiga/Alt qualifier). */
static UBYTE plain_ascii(SDL_Keycode sym, UWORD qual)
{
   switch(sym)
   {
   case SDLK_RETURN: case SDLK_KP_ENTER: return(13);
   case SDLK_BACKSPACE: return(8);
   case SDLK_TAB:       return(9);
   case SDLK_ESCAPE:    return(27);
   case SDLK_DELETE:    return(127);
   default: break;
   }
   if(sym >= 32 && sym < 127)
   {
      int c = (int)sym;
      if((qual & (IEQUALIFIER_LSHIFT | IEQUALIFIER_RSHIFT)) && islower(c))
         c = toupper(c);
      return((UBYTE)c);
   }
   return(0);
}

/* A printable key press waits for its SDL_TEXTINPUT, which gives the
 * character with the keyboard layout applied. */
static struct { int pending; UWORD raw; UBYTE ascii; UWORD qual;
                struct ShimScreen *s; } held;

static void flush_key(void)
{
   if(held.pending)
   {
      held.pending = 0;
      shim_input_key(held.s, held.raw, held.ascii, held.qual);
   }
}

/* First character of UTF-8 text as Latin-1, or 0 */
static UBYTE latin1(const char *t)
{
   const unsigned char *u = (const unsigned char *)t;
   if(u[0] < 0x80) return(u[0]);
   if((u[0] & 0xE0) == 0xC0 && (u[1] & 0xC0) == 0x80)
   {
      unsigned cp = ((u[0] & 0x1Fu) << 6) | (u[1] & 0x3Fu);
      return(cp < 256 ? (UBYTE)cp : 0);
   }
   return(0);
}

static struct ShimScreen *event_screen(Uint32 window_id)
{
   struct ShimScreen *s = screen_of_window(window_id);
   return(s ? s : shim_front_screen());
}

static Uint32 last_window_close = 0;   /* SDL_WINDOWEVENT_CLOSE ticks */

static void handle_event(SDL_Event *e)
{
   struct ShimScreen *s;
   int x, y, raw;
   UWORD q;

   if(e->type != SDL_TEXTINPUT) flush_key();
   switch(e->type)
   {
   case SDL_MOUSEMOTION:
      if((s = event_screen(e->motion.windowID)) &&
         to_screen(s, e->motion.x, e->motion.y, &x, &y))
         shim_input_mouse(s, x, y, qualifiers());
      break;
   case SDL_MOUSEBUTTONDOWN:
   case SDL_MOUSEBUTTONUP:
   {
      BOOL down = e->type == SDL_MOUSEBUTTONDOWN;
      int  b = e->button.button == SDL_BUTTON_LEFT  ? SHIM_LBUTTON :
               e->button.button == SDL_BUTTON_RIGHT ? SHIM_RBUTTON : 0;
      UWORD bit = b == SHIM_LBUTTON ? IEQUALIFIER_LEFTBUTTON
                                    : IEQUALIFIER_RBUTTON;
      if(!b) break;
      if(down) buttons_qual |= bit; else buttons_qual &= (UWORD)~bit;
      if((s = event_screen(e->button.windowID)) &&
         to_screen(s, e->button.x, e->button.y, &x, &y))
         shim_input_button(s, b, down, x, y, qualifiers());
      break;
   }
   case SDL_KEYDOWN:
   case SDL_KEYUP:
      if((raw = rawkey_of(e->key.keysym.scancode)) < 0) break;
      s = event_screen(e->key.windowID);
      q = qualifiers();
      if(e->type == SDL_KEYUP)
         shim_input_key(s, (UWORD)(raw | IECODE_UP_PREFIX), 0, q);
      else
      {
         SDL_Keycode sym = e->key.keysym.sym;
         BOOL amiga = (q & (IEQUALIFIER_LCOMMAND | IEQUALIFIER_RCOMMAND |
                            IEQUALIFIER_LALT | IEQUALIFIER_RALT |
                            IEQUALIFIER_CONTROL)) != 0;
         UBYTE a = plain_ascii(sym, q);
         if(e->key.repeat) q |= 0x0200;              /* IEQUALIFIER_REPEAT */
         if(a >= 32 && a < 127 && !amiga)
         {
            held.pending = 1; held.raw = (UWORD)raw; held.ascii = a;
            held.qual = q; held.s = s;
         }
         else
            shim_input_key(s, (UWORD)raw, a, q);
      }
      break;
   case SDL_TEXTINPUT:
      if(held.pending)
      {
         UBYTE c = latin1(e->text.text);
         if(c) held.ascii = c;
         flush_key();
      }
      break;
   case SDL_WINDOWEVENT:
      if(e->window.event == SDL_WINDOWEVENT_CLOSE)
      {
         last_window_close = SDL_GetTicks();
         if((s = event_screen(e->window.windowID))) shim_input_close(s);
      }
      else
         shim_gfx_dirty = 1;
      break;
   case SDL_MOUSEWHEEL:
      /* As the NewMouse driver: raw keys 0x7A (up) and 0x7B (down) */
      if(e->wheel.y && (s = event_screen(e->wheel.windowID)))
      {
         int up = e->wheel.direction == SDL_MOUSEWHEEL_FLIPPED
                  ? e->wheel.y < 0 : e->wheel.y > 0;
         UWORD k = up ? 0x7A : 0x7B;
         if(shim_input_wheel(s, up)) break;   /* over a console */
         shim_input_key(s, k, 0, qualifiers());
         shim_input_key(s, (UWORD)(k | IECODE_UP_PREFIX), 0, qualifiers());
      }
      break;
   case SDL_QUIT:
      /* SDL also sends this after the last window's close event: that
       * click has had its CLOSEWINDOW already. */
      if(last_window_close &&
         !SDL_TICKS_PASSED(SDL_GetTicks(), last_window_close + 250))
         break;
      shim_input_close(NULL);
      break;
   default:
      break;
   }
}

/* ================================================================ */
/* Event script (AMIGA_EVENT_SCRIPT)                                 */
/* ================================================================ */
static FILE  *script = NULL;
static int    script_open = 0;
static Uint32 script_until = 0;     /* "wait": ticks to wait for        */
static int    script_line = 0;

static void script_fail(const char *what, const char *line)
{
   fprintf(stderr, "amigashim: event script line %d: %s: %s\n", script_line,
           what, line);
}

static int script_key(struct ShimScreen *s, const char *name)
{
   static const struct { const char *n; UWORD raw; UBYTE a; } keys[] = {
      {"return", 0x44, 13}, {"escape", 0x45, 27}, {"backspace", 0x41, 8},
      {"delete", 0x46, 127}, {"tab", 0x42, 9}, {"up", 0x4C, 0},
      {"down", 0x4D, 0}, {"right", 0x4E, 0}, {"left", 0x4F, 0},
   };
   size_t i;
   if(!strncmp(name, "amiga-", 6) && name[6] && !name[7])
   {
      shim_input_key(s, 0x67, 0, 0);
      shim_input_key(s, 0x20, (UBYTE)name[6], IEQUALIFIER_RCOMMAND);
      shim_input_key(s, 0x20 | IECODE_UP_PREFIX, 0, IEQUALIFIER_RCOMMAND);
      shim_input_key(s, 0x67 | IECODE_UP_PREFIX, 0, 0);
      return(1);
   }
   for(i = 0; i < sizeof(keys) / sizeof(keys[0]); i++)
      if(!strcmp(name, keys[i].n))
      {
         shim_input_key(s, keys[i].raw, keys[i].a, 0);
         shim_input_key(s, keys[i].raw | IECODE_UP_PREFIX, 0, 0);
         return(1);
      }
   return(0);
}

/* Run script commands; `idle` is TRUE when called from Wait(). */
static void script_step(BOOL idle)
{
   char  line[512], cmd[32], *arg;
   struct ShimScreen *s;
   int   x1, y1, x2, y2;

   if(!script_open)
   {
      const char *path = getenv("AMIGA_EVENT_SCRIPT");
      script_open = 1;
      if(path && *path && !(script = fopen(path, "r")))
         fprintf(stderr, "amigashim: cannot read event script %s: %s\n",
                 path, strerror(errno));
   }
   if(!script) return;
   if(script_until && !SDL_TICKS_PASSED(SDL_GetTicks(), script_until)) return;
   script_until = 0;
   if(!(s = shim_front_screen())) return;

   for(;;)
   {
      long pos = ftell(script);
      size_t n;
      if(!fgets(line, sizeof(line), script))
      {
         fclose(script);
         script = NULL;
         return;
      }
      script_line++;
      n = strlen(line);
      while(n && (line[n - 1] == '\n' || line[n - 1] == '\r')) line[--n] = 0;
      if(line[0] == '#') continue;
      cmd[0] = 0;
      if(sscanf(line, " %31s", cmd) != 1) continue;
      arg = strstr(line, cmd) + strlen(cmd);
      while(*arg == ' ' || *arg == '\t') arg++;

      if(!strcmp(cmd, "idle"))
      {
         if(!idle) { fseek(script, pos, SEEK_SET); script_line--; return; }
         continue;
      }
      if(!strcmp(cmd, "wait"))
      {
         script_until = SDL_GetTicks() + (Uint32)atoi(arg);
         if(!script_until) script_until = 1;
         return;
      }
      if(!strcmp(cmd, "dump"))
      {
         if(!shim_display_dump(arg)) script_fail("cannot write", arg);
         continue;
      }
      if(!strcmp(cmd, "dumpfine"))
      {
         if(!dump(arg, TRUE)) script_fail("cannot write", arg);
         continue;
      }
      if(!strcmp(cmd, "quit")) exit(atoi(arg));
      if(!strcmp(cmd, "type"))
      {
         for(; *arg; arg++)
         {
            shim_input_key(s, 0x40, (UBYTE)*arg, 0);
            shim_input_key(s, 0x40 | IECODE_UP_PREFIX, 0, 0);
         }
         return;
      }
      if(!strcmp(cmd, "key"))
      {
         if(!script_key(s, arg)) script_fail("unknown key", arg);
         return;
      }
      if(!strcmp(cmd, "menu") &&
         sscanf(arg, "%d %d %d %d", &x1, &y1, &x2, &y2) == 4)
      {
         shim_input_mouse(s, x1, y1, 0);
         shim_input_button(s, SHIM_RBUTTON, TRUE, x1, y1, IEQUALIFIER_RBUTTON);
         shim_input_mouse(s, x2, y2, IEQUALIFIER_RBUTTON);
         shim_input_button(s, SHIM_RBUTTON, FALSE, x2, y2, 0);
         return;
      }
      if(sscanf(arg, "%d %d", &x1, &y1) == 2)
      {
         if(!strcmp(cmd, "move"))  { shim_input_mouse(s, x1, y1, 0); return; }
         if(!strcmp(cmd, "click"))
         {
            shim_input_mouse(s, x1, y1, 0);
            shim_input_button(s, SHIM_LBUTTON, TRUE, x1, y1,
                              IEQUALIFIER_LEFTBUTTON);
            shim_input_button(s, SHIM_LBUTTON, FALSE, x1, y1, 0);
            return;
         }
         if(!strcmp(cmd, "down") || !strcmp(cmd, "up") ||
            !strcmp(cmd, "rdown") || !strcmp(cmd, "rup"))
         {
            BOOL r = cmd[0] == 'r', d = strstr(cmd, "down") != NULL;
            shim_input_mouse(s, x1, y1, 0);
            shim_input_button(s, r ? SHIM_RBUTTON : SHIM_LBUTTON, d, x1, y1,
                              d ? (r ? IEQUALIFIER_RBUTTON
                                     : IEQUALIFIER_LEFTBUTTON) : 0);
            return;
         }
      }
      script_fail("cannot understand", line);
   }
}

/* ================================================================ */
/* Pumping                                                           */
/* ================================================================ */
static Uint32 last_tick = 0, last_present = 0, last_poll = 0;

void shim_display_pump(int timeout_ms)
{
   SDL_Event e;
   Uint32 now;

   if(!sdl_up) return;
   shim_free_replied();
   if(timeout_ms > 0 && !script_until && script)
      timeout_ms = 1;
   if(timeout_ms > 0 ? SDL_WaitEventTimeout(&e, timeout_ms) : SDL_PollEvent(&e))
   {
      do
      {
         if(e.type != wake_event) handle_event(&e);
      } while(SDL_PollEvent(&e));
   }
   flush_key();
   now = SDL_GetTicks();
   if(SDL_TICKS_PASSED(now, last_tick + 100))
   {
      last_tick = now;
      shim_input_tick();
   }
   if(shim_gfx_dirty && SDL_TICKS_PASSED(now, last_present + 15))
   {
      last_present = now;
      present_all();
   }
}

/* Called repeatedly while the program's task is in Wait(), e.g. in
 * WaitPort(window->UserPort): whatever it drew is shown at once, before
 * blocking for events. */
static void wait_hook(void)
{
   if(sdl_up && shim_gfx_dirty)
   {
      present_all();
      last_present = SDL_GetTicks();
   }
   script_step(TRUE);
   shim_display_pump(20);
}

/* Called (exec lock held) when the waiting task is signalled. */
static void wake_hook(void)
{
   SDL_Event e;
   if(!sdl_up) return;
   memset(&e, 0, sizeof(e));
   e.type = wake_event;
   SDL_PushEvent(&e);
}

/* GetMsg() found the port empty: a program polling in a loop (AMPlot
 * checks for an abort at each step of a fitted curve). Pumping can take
 * many milliseconds (showing the window), so the gap to the next pump is
 * nine times as long as this one took: polling takes at most a tenth of
 * the time, and input still arrives within a fraction of a second */
static void poll_hook(void)
{
   static Uint32 gap = 5;
   Uint32 now = SDL_GetTicks(), took;
   if(!SDL_TICKS_PASSED(now, last_poll + gap)) return;
   script_step(FALSE);
   shim_display_pump(0);
   last_poll = SDL_GetTicks();
   took = last_poll - now;
   gap = 5 + 9 * (took < 30 ? took : 30);
}

/* A buffer swap: show it now, then keep to AMIGA_FPS. */
void shim_display_frame(void)
{
   static int    fps = -1;
   static Uint64 next = 0;
   Uint64 now, freq;

   if(!sdl_up) return;
   if(fps < 0) fps = env_int("AMIGA_FPS", 50, 0, 1000);
   present_all();
   last_present = SDL_GetTicks();
   script_step(FALSE);
   shim_display_pump(0);
   if(!fps) return;
   freq = SDL_GetPerformanceFrequency();
   now  = SDL_GetPerformanceCounter();
   if(next > now && next - now < freq)
   {
      Uint32 ms = (Uint32)((next - now) * 1000 / freq);
      if(ms) SDL_Delay(ms);
      next += freq / (Uint64)fps;
   }
   else
      next = now + freq / (Uint64)fps;
}

/* ================================================================ */
/* Native windows: the SDL backend has none (see shim_internal.h)    */
/* ================================================================ */
BOOL shim_native(void) { return(FALSE); }
void shim_native_window_open(struct ShimWindow *sw)     { (void)sw; }
void shim_native_window_close(struct ShimWindow *sw)    { (void)sw; }
void shim_native_window_activate(struct ShimWindow *sw) { (void)sw; }
void shim_native_window_state(struct Window *w)         { (void)w; }
void shim_native_window_size(struct ShimWindow *sw)     { (void)sw; }
void shim_native_menus(struct Window *w)                { (void)w; }
void shim_native_gadget(struct Window *w, struct Gadget *g)
{
   (void)w; (void)g;
}
BOOL shim_native_activate_string(struct Window *w, struct Gadget *g)
{
   (void)w; (void)g;
   return(FALSE);
}
BOOL shim_native_file_request(struct Window *parent, const char *title,
                              const char *oktext, BOOL save, BOOL drawers,
                              char *dir, size_t dirsize, char *file,
                              size_t filesize, const char *pattern, BOOL *ok)
{
   (void)parent; (void)title; (void)oktext; (void)save; (void)drawers;
   (void)dir; (void)dirsize; (void)file; (void)filesize; (void)pattern;
   *ok = FALSE;
   return(FALSE);
}
BOOL shim_native_auto_request(struct Window *w, const char *body,
                              const char *pos, const char *neg, BOOL *result)
{
   (void)w; (void)body; (void)pos; (void)neg;
   *result = FALSE;
   return(FALSE);
}
void shim_display_lower(struct ShimScreen *s) { (void)s; }
/* The whole screen is one picture here: no host-pixel windows */
int  shim_display_host_scale(void) { return(1); }
void shim_display_host_size(int *w, int *h) { *w = *h = 0; }
BOOL shim_native_font_request(struct Window *w, const char *title,
                              char *name, int namelen, double *size,
                              const char *sample, int *result)
{
   (void)w; (void)title; (void)name; (void)namelen; (void)size;
   (void)sample;
   *result = 0;
   return(FALSE);
}

BOOL shim_native_dialogs(void) { return(FALSE); }

BOOL shim_native_palette_request(struct Window *w, const char *title,
                                 int first, int count, int current,
                                 int *result)
{
   (void)w; (void)title; (void)first; (void)count; (void)current;
   *result = -1;
   return(FALSE);
}
