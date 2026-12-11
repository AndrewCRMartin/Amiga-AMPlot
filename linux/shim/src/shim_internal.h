/* Internals shared by the graphics, intuition and display (amiga_gtk.c
 * or amiga_sdl.c) parts of the shim. Nothing in the original MoG sources includes this.
 *
 * Model
 * -----
 * Bitmaps stay planar, laid out exactly as on the Amiga: Depth planes of
 * BytesPerRow * Rows bytes, the first byte of a row holding its leftmost
 * 8 pixels (bit 7 = leftmost). The original code fills and copies planes
 * itself (movewords, BltBitMap, the double buffer, the IFF writer), so
 * this is the representation it expects. The display backend turns the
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
   int                host;          /* a WA_HostPixels window's       */
   int                pscale;        /* patterns' pixel size (0 = 1)   */
   int                patsub;        /* pixels of the line pattern's
                                        current bit drawn (pscale > 1) */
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
   void              *display;            /* display backend data      */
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
   int                ptr_kind;           /* SetHostPointer(): 0: none */
   unsigned long      active_seq;         /* when last activated; 0: never */
   void              *native;             /* host window (amiga_gtk.c) */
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
/* Built-in font text of cw x ch cells, top row at `top`, where the rp's
 * bitmap has a fine picture: drawn there in the desktop's monospace
 * font (and the built-in glyphs into the bitmap). FALSE if not done. */
BOOL  shim_fine_cell_text(struct RastPort *rp, int x, int top,
                          const char *s, int n, int fg, int bg, int mode,
                          int cw, int ch);
void  shim_rp_image(struct RastPort *rp, struct Image *image, int x, int y);
/* The pen seen at (x, y) through a RastPort, or -1 outside it */
int   shim_rp_read(struct RastPort *rp, int x, int y);
/* Colour `i` of a ColorMap as 0xRRGGBB (8 bits per gun) */
ULONG shim_cm_rgb24(const struct ColorMap *cm, int i);
const UBYTE *shim_font_glyph(unsigned char c);

/* A screen pixel as seen by something at depth z (reads or writes the
 * saved copy of a cover in front of z where there is one). */
int   shim_screen_get(struct ShimScreen *s, int z, int x, int y);
/* A screen's pixels w x h at (x, y), as seen from depth z, with their
 * fine pixels, into bm (allocated here; free with shim_bm_free()), and
 * back to (x, y) */
BOOL  shim_screen_save(struct ShimScreen *s, int z, int x, int y,
                       struct BitMap *bm, int w, int h);
void  shim_screen_restore(struct ShimScreen *s, int z, int x, int y,
                          const struct BitMap *bm);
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
   /* Antialiased text: a fine pixel shows pix over `under`, mix/255 of
    * `under` showing through (0: pix alone, as drawing other than text
    * leaves it) */
   UBYTE               *mix;
   UBYTE               *under;
};
struct ShimFine *shim_fine_attach(struct BitMap *bm, int fx, int fy,
                                  int width);
struct ShimFine *shim_fine_of(const struct BitMap *bm);
/* The one of scale fx x fy, if any: a bitmap may have one of each */
struct ShimFine *shim_fine_find(const struct BitMap *bm, int fx, int fy);
/* shim_fine_attach() for the bitmap's top left w x h only */
struct ShimFine *shim_fine_attach_part(struct BitMap *bm, int fx, int fy,
                                       int width, int w, int h);
void  shim_fine_detach(const struct BitMap *bm);   /* shim_bm_free does */
/* Fine text (shim_fonts.c). The fine picture behind rp's drawing, if
 * any (its fx, fy); shim_fine_text_box() shows the rp's pixels x0..x1,
 * y0..y1 from the fine picture (as they are now), before the text is
 * drawn into it with shim_fine_text_pixel() (a bitmap pixel, which
 * stays shown from the fine picture) and shim_fine_text_cover() (fine
 * pixel X, Y of the rp, counted from its origin times fx, fy: pen at
 * coverage cov of 255 over what is there). */
const struct ShimFine *shim_fine_rp(struct RastPort *rp);
void  shim_fine_text_box(struct RastPort *rp, int x0, int y0, int x1,
                         int y1);
void  shim_fine_text_pixel(struct RastPort *rp, int x, int y, int pen);
void  shim_fine_text_cover(struct RastPort *rp, int X, int Y, int pen,
                           int cov);
/* A fine pixel's colour: pix over under by mix (0xRRGGBB values) */
static inline unsigned int shim_fine_blend(unsigned int fg, unsigned int bg,
                                           int mix)
{
   unsigned int r = (((fg >> 16) & 0xFF) * (255u - (unsigned)mix) +
                     ((bg >> 16) & 0xFF) * (unsigned)mix) / 255u;
   unsigned int g = (((fg >> 8) & 0xFF) * (255u - (unsigned)mix) +
                     ((bg >> 8) & 0xFF) * (unsigned)mix) / 255u;
   unsigned int b = ((fg & 0xFF) * (255u - (unsigned)mix) +
                     (bg & 0xFF) * (unsigned)mix) / 255u;
   return((fg & 0xFF000000u) | (r << 16) | (g << 8) | b);
}

/* Cover management: put/remove a cover (saves or restores pixels). */
struct ShimCover *shim_cover_add(struct ShimScreen *s, int x, int y,
                                 int w, int h, int z);
void  shim_cover_remove(struct ShimScreen *s, struct ShimCover *c);

/* ---------------------------------------------------------------- */
/* Display (amiga_gtk.c, or amiga_sdl.c: AMIGA_BACKEND in CMake)    */
/* ---------------------------------------------------------------- */
BOOL  shim_display_open(struct ShimScreen *s);
void  shim_display_close(struct ShimScreen *s);
void  shim_display_present(struct ShimScreen *s);
/* Handle host events; wait up to timeout_ms for one (0 = poll). */
void  shim_display_pump(int timeout_ms);
/* A display buffer swap (MrgCop/MakeScreen): paced to AMIGA_FPS. */
void  shim_display_frame(void);
/* kind: a desktop pointer (HOSTPOINTER_*: amiga_host.h) in place of
 * the sprite data, or 0 */
void  shim_display_pointer(struct ShimScreen *s, UWORD *data, int height,
                           int width, int xoff, int yoff, int kind);
void  shim_display_raise(struct ShimScreen *s);
/* Write the displayed image of the front screen as a PPM (P6) file. */
BOOL  shim_display_dump(const char *path);
void  shim_display_set_scale(int scale);  /* default window multiplier */
/* Can a display be opened at all (the backend initialised)? */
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
/* An item (or sub-item, sub NULL for none) picked from a host menu bar:
 * checks it as Intuition would and sends MENUPICK. */
void  shim_menu_select(struct Window *w, struct Menu *mu,
                       struct MenuItem *item, struct MenuItem *sub,
                       UWORD qual);

/* ---------------------------------------------------------------- */
/* Native windows (amiga_gtk.c; the SDL backend has none)            */
/* ---------------------------------------------------------------- */
/* With native windows, every Intuition window is a host window with
 * the desktop's title bar, its menu strip is a host menu bar, and the
 * gadgets shim_gadget_kind() recognises are host widgets: the shim
 * draws none of these into the bitmap. Pictures are still drawn into
 * the screen bitmap as before; each host window shows its part of it,
 * as seen from the window's depth (covers in front of it left out). */
BOOL  shim_native(void);
void  shim_native_window_open(struct ShimWindow *sw);
void  shim_native_window_close(struct ShimWindow *sw);
void  shim_native_window_activate(struct ShimWindow *sw);
/* A requester was put up or taken down: input to it blocked or not */
void  shim_native_window_state(struct Window *w);
/* The window has a new size (SizeWindow() and the like, or the host
 * window was resized: shim_input_size()) */
void  shim_native_window_size(struct ShimWindow *sw);
/* The user resized the host window of sw to width x height (the
 * window's whole size, borders included): kept to its limits and the
 * screen, then NEWSIZE (shim_intuition.c) */
void  shim_input_size(struct ShimWindow *sw, int width, int height);
/* A window's new size, to a console in it (shim_console.c) */
void  shim_console_window_size(struct Window *w);
/* A console's scroll bar: a press at (x, y) in the window (TRUE if it
 * was on the scroll bar), dragging its knob (screen coordinates) and
 * letting go; the wheel over the window (lines: + down, - up; TRUE if
 * the window has a console) */
BOOL  shim_console_press(struct Window *w, int x, int y);
BOOL  shim_console_dragging(void);
void  shim_console_drag(int x, int y);
void  shim_console_release(void);
BOOL  shim_console_wheel(struct Window *w, int lines);
/* The mouse wheel over the screen (the window under the pointer, or the
 * host window it came from): TRUE if a console there took it; if not,
 * the backend sends it as raw keys 0x7A/0x7B to the active window */
BOOL  shim_input_wheel(struct ShimScreen *s, BOOL up);
/* The menu strip was set, cleared or an item en/disabled */
void  shim_native_menus(struct Window *w);
/* A gadget was drawn, added, removed or changed state */
void  shim_native_gadget(struct Window *w, struct Gadget *g);
/* ActivateGadget() on a string gadget shown as a host widget */
BOOL  shim_native_activate_string(struct Window *w, struct Gadget *g);
/* Does name match the AmigaDOS pattern (#?, ?, #c, (a|b)), ignoring
 * case? (shim_asl.c) */
int   shim_pattern_match(const char *pattern, const char *name);
/* The file requester (shim_asl.c): TRUE if the host one was used, with
 * *ok set if a file was chosen (dir and file then hold it). */
BOOL  shim_native_file_request(struct Window *parent, const char *title,
                               const char *oktext, BOOL save, BOOL drawers,
                               char *dir, size_t dirsize, char *file,
                               size_t filesize, const char *pattern,
                               BOOL *ok);
/* AutoRequest(): TRUE if the host showed it, with *result set (TRUE for
 * the positive choice). body: its lines; pos/neg: button texts, either
 * NULL. Latin-1. */
BOOL  shim_native_auto_request(struct Window *w, const char *body,
                               const char *pos, const char *neg,
                               BOOL *result);
void  shim_display_lower(struct ShimScreen *s);
/* HostScale() (amiga_host.h): desktop pixels for an Amiga pixel at
 * which the backend shows Amiga windows, when host-pixel windows are
 * shown as they are; 1 if it has none */
int   shim_display_host_scale(void);
/* HostPaletteRequest() (amiga_host.h): FALSE where there is no such
 * dialog (SDL); else *result is the colour chosen, or -1 (Cancel) */
/* The standard PostScript fonts (shim_fonts.c): a family, its styles
 * (up to 4; psname NULL after the last), then a NULL family */
struct ShimPSFamily {
   const char *family;                  /* as the user sees it         */
   const char *alias;                   /* fontconfig's name for it    */
   const char *urw;                     /* the URW font made to match  */
   struct {
      const char *psname;               /* "Times-BoldItalic"          */
      const char *label;                /* "Bold Italic"               */
      const char *fcstyle;              /* the URW font's style        */
   } style[4];
};
extern const struct ShimPSFamily shim_psfonts[];
const struct ShimPSFamily *shim_psfont_find(const char *name, int *style);
/* A matched FcPattern * for a standard PostScript font, or NULL (none,
 * or no fontconfig) */
void *shim_psfont_match(const char *psname);
/* HostFontRequest() (amiga_host.h): FALSE where there is no such dialog
 * (SDL); else *result is 1 (OK: name and *size set) or 0 (Cancel) */
BOOL  shim_native_font_request(struct Window *w, const char *title,
                               char *name, int namelen, double *size,
                               const char *sample, int *result);
/* Whether the desktop's dialogs (HostDialogs()) are there */
BOOL  shim_native_dialogs(void);
BOOL  shim_native_palette_request(struct Window *w, const char *title,
                                  int first, int count, int current,
                                  int *result);
/* HostDisplaySize() (amiga_host.h): the desktop's work area, or 0 x 0 */
void  shim_display_host_size(int *w, int *h);
/* Input from a host window (the event lands in that window, whatever
 * else covers that place in the screen bitmap) */
void  shim_input_target(struct ShimWindow *sw);
void  shim_input_activate(struct ShimWindow *sw);
/* The window that is active (keyboard input), or NULL */
struct ShimWindow *shim_active_window(void);

/* What a gadget is shown as when it is a host widget */
enum {
   SHIM_GK_NONE = 0,     /* drawn by the shim (images, list areas...)  */
   SHIM_GK_BUTTON,       /* a boolean gadget with text                 */
   SHIM_GK_CHECK,        /* toggle-select gadget drawn with borders    */
   SHIM_GK_RADIO,        /* STSLib mutual-exclude gadget               */
   SHIM_GK_CYCLE,        /* STSLib cycle gadget (choices in UserData)  */
   SHIM_GK_STRING,
   SHIM_GK_PROP,
   SHIM_GK_LABEL         /* zero-sized: its texts and frames (STSLib)  */
};
int   shim_gadget_kind(struct Window *w, struct Requester *req,
                       struct Gadget *g);
/* A host widget was clicked: as a press and release on the gadget */
void  shim_gadget_click(struct Window *w, struct Gadget *g, UWORD qual);
/* A host string widget: its text changed (into Buffer) or it ended */
void  shim_gadget_string_set(struct Gadget *g, const char *latin1);
void  shim_gadget_string_done(struct Window *w, struct Gadget *g);
/* A host slider moved (pot 0..MAXPOT); state 0: press, 1: move,
 * 2: release, 3: a single change (keyboard) */
void  shim_gadget_prop_set(struct Window *w, struct Gadget *g, UWORD pot,
                           int state);
/* A screen pixel as seen by something at depth z: the bitmap it comes
 * from (the screen's, or the saved copy of a cover in front of z) with
 * (x, y) made relative to it; NULL outside the screen. */
struct BitMap *shim_screen_source(struct ShimScreen *s, int z, int *x,
                                  int *y);
#endif
