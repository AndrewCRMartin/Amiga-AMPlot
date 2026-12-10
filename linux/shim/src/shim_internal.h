/* Internals shared by the graphics, intuition and SDL2 display parts of
 * the shim. Nothing in the original MoG sources includes this.
 *
 * Model
 * -----
 * Bitmaps stay planar, laid out exactly as on the Amiga: Depth planes of
 * BytesPerRow * Rows bytes, the first byte of a row holding its leftmost
 * 8 pixels (bit 7 = leftmost). The original code fills and copies planes
 * itself (movewords, BltBitMap, the double buffer, the IFF writer), so
 * this is the representation it expects. The SDL2 backend turns the
 * displayed bitmap (screen->ViewPort.RasInfo->BitMap) into 32-bit pixels
 * through the screen's 12-bit palette when it presents a frame.
 *
 * Layers. Windows and requesters draw into the screen bitmap through
 * their RastPort's Layer, which gives the origin and the clip rectangle.
 * Every window that is not a backdrop, every requester and an open menu
 * is a "cover": when it appears it saves the pixels underneath it, and
 * drawing that lands under a cover belonging to something in front goes
 * into that saved copy instead (as an Amiga smart-refresh layer would).
 * When the cover goes away the saved pixels come back. */
#ifndef SHIM_INTERNAL_H
#define SHIM_INTERNAL_H
#include <proto/all.h>
#include <graphics/gfxbase.h>
#include <intuition/intuitionbase.h>

/* ---------------------------------------------------------------- */
/* Covers and layers                                                 */
/* ---------------------------------------------------------------- */
struct ShimScreen;

struct ShimCover {
   struct ShimCover *next;           /* in the screen's list           */
   int               x, y, w, h;     /* screen coordinates             */
   int               z;              /* higher = in front              */
   struct BitMap     save;           /* what was underneath            */
};

struct ShimLayer {
   struct Layer       layer;         /* first: rp->Layer points here   */
   struct ShimScreen *screen;
   int                z;             /* the owner's stacking position  */
};

/* ---------------------------------------------------------------- */
/* Screens and windows (the public structure comes first)            */
/* ---------------------------------------------------------------- */
#define SHIM_NPENS 12

struct ShimScreen {
   struct Screen      screen;
   struct RasInfo     rasinfo;
   struct ColorMap    colormap;
   UWORD              colors[256];        /* ColorTable: high nibbles   */
   UWORD              lowcolors[256];     /* LowColorBits: low nibbles  */
   UWORD              pens[SHIM_NPENS];   /* DrawInfo pens (SA_Pens)   */
   char              *pubname;
   struct ShimCover  *covers;
   int                next_z;
   int                next_backdrop_z;
   int                xunit, yunit;       /* display pixel aspect      */
   void              *display;            /* SDL backend data          */
   struct ShimScreen *next;
};

struct ShimWindow {
   struct Window      window;
   struct RastPort    rp;
   struct ShimLayer   layer;
   struct ShimCover  *cover;              /* NULL for backdrop windows */
   struct MsgPort    *own_port;           /* the UserPort Intuition made */
   UWORD             *ptr_data;           /* SetPointer() sprite       */
   int                ptr_h, ptr_w, ptr_x, ptr_y;
   unsigned long      active_seq;         /* when last activated; 0: never */
   struct ShimWindow *next;               /* all windows, any screen   */
};

/* What Request() keeps for an open requester; req->ReqLayer points at
 * `layer`, whose rp is `rp`. */
struct ShimReq {
   struct ShimLayer   layer;
   struct RastPort    rp;
   struct ShimCover  *cover;
   struct Requester  *req;
   struct Window     *window;
   struct ShimReq    *next;
};

/* Stacking: backdrop windows, then other windows (each followed by room
 * for its requesters), then an open menu. */
#define SHIM_Z_BACKDROP   1
#define SHIM_Z_WINDOW     1000000
#define SHIM_Z_STEP       1000
#define SHIM_Z_MENU       0x7FFFFF00

/* DrawInfo pen indices (SA_Pens order) */
#define SHIM_DETAILPEN     0
#define SHIM_BLOCKPEN      1
#define SHIM_TEXTPEN       2
#define SHIM_SHINEPEN      3
#define SHIM_SHADOWPEN     4
#define SHIM_FILLPEN       5
#define SHIM_FILLTEXTPEN   6
#define SHIM_BACKGROUNDPEN 7
#define SHIM_HIGHLIGHTTEXTPEN 8

extern struct ShimScreen *shim_screens;
extern struct ShimWindow *shim_windows;

/* ---------------------------------------------------------------- */
/* graphics (shim_graphics.c)                                        */
/* ---------------------------------------------------------------- */
#define SHIM_FONT_W 8
#define SHIM_FONT_H 8
#define SHIM_FONT_BASELINE 6

/* Set when a pixel of any bitmap changes; the display presents then. */
extern int shim_gfx_dirty;

int   shim_bm_width(const struct BitMap *bm);
int   shim_bm_get(const struct BitMap *bm, int x, int y);
void  shim_bm_put(struct BitMap *bm, int x, int y, int pen, UBYTE mask);
BOOL  shim_bm_alloc(struct BitMap *bm, int depth, int w, int h);
void  shim_bm_free(struct BitMap *bm);
/* Copy a rectangle between bitmaps (plain copy, all planes). */
void  shim_bm_copy(const struct BitMap *src, int sx, int sy,
                   struct BitMap *dst, int dx, int dy, int w, int h);

/* Draw through a RastPort (layer origin, clipping and covers apply).
 * op: SHIM_OP_PEN writes `pen`, SHIM_OP_XOR complements. */
#define SHIM_OP_PEN 0
#define SHIM_OP_XOR 1
void  shim_rp_pixel(struct RastPort *rp, int x, int y, int op, int pen);
void  shim_rp_rect(struct RastPort *rp, int x0, int y0, int x1, int y1,
                   int op, int pen);
void  shim_rp_line(struct RastPort *rp, int x0, int y0, int x1, int y1,
                   int op, int pen);
void  shim_rp_text(struct RastPort *rp, int x, int top, const char *s,
                   int n, int fg, int bg, int mode);
/* The same, with each glyph scaled to cw x ch pixels (shim_fonts.c) */
void  shim_rp_text_sized(struct RastPort *rp, int x, int top, const char *s,
                         int n, int fg, int bg, int mode, int cw, int ch);
/* The baseline (row from the top) of the built-in font scaled to ch */
int   shim_font_baseline(int ch);
/* Text in the RastPort's font, if it is an installed font (shim_fonts.c):
 * draws with the baseline at y and returns the width drawn; -1 if the
 * font is the built-in one. */
int   shim_font_text(struct RastPort *rp, int x, int y, const char *s,
                     int n, int fg, int bg, int mode);
/* The width of the same, or -1 */
int   shim_font_length(struct RastPort *rp, const char *s, int n);
void  shim_rp_image(struct RastPort *rp, struct Image *image, int x, int y);
/* The pen seen at (x, y) through a RastPort, or -1 outside it */
int   shim_rp_read(struct RastPort *rp, int x, int y);
/* Colour `i` of a ColorMap as 0xRRGGBB (8 bits per gun) */
ULONG shim_cm_rgb24(const struct ColorMap *cm, int i);
const UBYTE *shim_font_glyph(unsigned char c);

/* A screen pixel as seen by something at depth z (reads or writes the
 * saved copy of a cover in front of z where there is one). */
int   shim_screen_get(struct ShimScreen *s, int z, int x, int y);
void  shim_screen_put(struct ShimScreen *s, int z, int x, int y, int pen);

/* Fine lines. A screen shown k times larger (AMIGA_SCALE, or MoG's
 * choice for a large DISPLAY) keeps, beside its bitmap, a picture k
 * times finer: fx by fy fine pixels for each bitmap pixel. Lines drawn
 * with Draw() go into both: the bitmap as on the Amiga (so ReadPixel,
 * blits and covers see the usual pixels) and the fine picture as a thin
 * line through the same pixel centres. A bitmap pixel is shown from the
 * fine picture only while its `cell` flag is set: Draw() sets it, any
 * other write to that pixel clears it, so text, fills, images and blits
 * look as before. Covers (menus, requesters, windows) save and restore
 * the fine picture with the pixels. */
struct ShimFine {
   struct ShimFine     *next;
   const struct BitMap *bm;
   int                  w, h;       /* the bitmap's pixels             */
   int                  fx, fy;     /* fine pixels per bitmap pixel    */
   int                  width;      /* line width, fine pixels         */
   UBYTE               *cell;       /* w*h: 1 = shown from the fine one */
   UBYTE               *pix;        /* (w*fx)*(h*fy) pens               */
};
struct ShimFine *shim_fine_attach(struct BitMap *bm, int fx, int fy,
                                  int width);
struct ShimFine *shim_fine_of(const struct BitMap *bm);
void  shim_fine_detach(const struct BitMap *bm);   /* shim_bm_free does */

/* Cover management: put/remove a cover (saves or restores pixels). */
struct ShimCover *shim_cover_add(struct ShimScreen *s, int x, int y,
                                 int w, int h, int z);
void  shim_cover_remove(struct ShimScreen *s, struct ShimCover *c);

/* ---------------------------------------------------------------- */
/* SDL2 display (amiga_sdl.c)                                        */
/* ---------------------------------------------------------------- */
BOOL  shim_display_open(struct ShimScreen *s);
void  shim_display_close(struct ShimScreen *s);
void  shim_display_present(struct ShimScreen *s);
/* Handle host events; wait up to timeout_ms for one (0 = poll). */
void  shim_display_pump(int timeout_ms);
/* A display buffer swap (MrgCop/MakeScreen): paced to AMIGA_FPS. */
void  shim_display_frame(void);
void  shim_display_pointer(struct ShimScreen *s, UWORD *data, int height,
                           int width, int xoff, int yoff);
void  shim_display_raise(struct ShimScreen *s);
/* Write the displayed image of the front screen as a PPM (P6) file. */
BOOL  shim_display_dump(const char *path);
void  shim_display_set_scale(int scale);  /* default window multiplier */
/* Can a display be opened at all (SDL video initialised)? */
BOOL  shim_display_available(void);

/* ---------------------------------------------------------------- */
/* intuition input (shim_intuition.c), called by the display         */
/* ---------------------------------------------------------------- */
#define SHIM_LBUTTON 1
#define SHIM_RBUTTON 2
void  shim_input_mouse(struct ShimScreen *s, int x, int y, UWORD qual);
void  shim_input_button(struct ShimScreen *s, int button, BOOL down,
                        int x, int y, UWORD qual);
/* rawkey: Amiga raw key code (| IECODE_UP_PREFIX on release);
 * ascii: the character it produces, 0 if none. */
void  shim_input_key(struct ShimScreen *s, UWORD rawkey, UBYTE ascii,
                     UWORD qual);
void  shim_input_close(struct ShimScreen *s);
void  shim_input_tick(void);             /* ~10 times a second       */

/* ---------------------------------------------------------------- */
/* intuition internals shared by shim_intuition/gadgets/menus.c      */
/* ---------------------------------------------------------------- */
struct ShimScreen *shim_front_screen(void);
struct ShimWindow *shim_window_of(struct Window *w);
void  shim_idcmp(struct Window *w, ULONG class, UWORD code, UWORD qual,
                 APTR iaddress);
void  shim_free_replied(void);
UWORD shim_pen(struct ShimScreen *s, int which);

/* gadgets (shim_gadgets.c) */
struct RastPort *shim_gadget_rp(struct Window *w, struct Requester *req);
void  shim_gadget_box(struct Window *w, struct Requester *req,
                      struct Gadget *g, int *x, int *y, int *wd, int *ht);
void  shim_gadget_render(struct Window *w, struct Requester *req,
                         struct Gadget *g);
void  shim_gadget_forget(struct Gadget *g);
/* Pointer pressed at window coordinates: TRUE if a gadget took it. */
BOOL  shim_gadget_press(struct Window *w, struct Requester *req,
                        int x, int y, UWORD qual);
void  shim_gadget_move(int sx, int sy, UWORD qual);   /* screen coords */
void  shim_gadget_release(int sx, int sy, UWORD qual);
BOOL  shim_gadget_tracking(void);
BOOL  shim_gadget_key(UWORD rawkey, UBYTE ascii, UWORD qual);
BOOL  shim_gadget_activate_string(struct Window *w, struct Requester *req,
                                  struct Gadget *g);
void  shim_gadget_deactivate(struct Window *w);

/* requesters (shim_intuition.c) */
struct ShimReq   *shim_req_of(struct Requester *req);
void  shim_end_request(struct Requester *req, struct Window *w);
void  shim_menu_cancel_window(struct Window *w);

/* menus (shim_menus.c) */
void  shim_menu_start(struct ShimScreen *s, struct Window *w, int x, int y);
void  shim_menu_move(int x, int y);
void  shim_menu_end(int x, int y, UWORD qual);
BOOL  shim_menu_active(void);
BOOL  shim_menu_shortcut(struct Window *w, UBYTE ascii, UWORD qual);
#endif
