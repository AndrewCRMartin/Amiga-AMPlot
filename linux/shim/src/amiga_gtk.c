/* GTK 3 display and input for the AmigaOS shim: native windows.
 *
 * Every Intuition window is a GTK window, with the desktop's title bar
 * and close button. Its menu strip is a GTK menu bar, the gadgets
 * shim_gadget_kind() recognises are GTK widgets (buttons, check boxes,
 * radio buttons, combo boxes for STSLib's cycle gadgets, entries and
 * sliders; STSLib's text labels are GTK labels and its frames GTK
 * frames), AutoRequest() is a GTK message box and asl.library's file
 * requester is the desktop's file chooser (shown for saving when the
 * request is for a file to write: see shim_asl.c).
 *
 * Everything else is drawn as before into the screen bitmap
 * (shim_internal.h), and each GTK window shows its own part of it: the
 * window's inner area (inside the Amiga borders, which are not shown),
 * as seen from the window's depth, so other windows in front of it in
 * the screen bitmap do not show through. In a window whose gadgets are
 * all GTK widgets (a requester), pen 0 is left transparent so the
 * desktop theme's background shows. Windows other than the first are
 * kept above it (transient), placed where they are on the Amiga screen
 * relative to it.
 *
 * The picture is AMIGA_SCALE times the Amiga's size (default: as large
 * as fits the desktop, at most 4); Draw()'s lines are drawn finer at a
 * scale of 2 or more (AMIGA_FINE, as in the SDL backend).
 *
 * Keyboard: keys go to GTK first (menu shortcuts are Ctrl+key, entries
 * edit as usual); keys GTK does not use go to the active window as
 * RAWKEY/VANILLAKEY, with the Windows/Super key or Alt as the Amiga key
 * (so Super+key also picks a menu item).
 *
 * Environment
 *   AMIGA_SCALE         picture size multiplier (1..16)
 *   AMIGA_FINE          width of Draw()'s lines in host pixels (0: off)
 *   AMIGA_FPS           pace of buffer swaps (default 50; 0 = unpaced)
 *   AMIGA_EVENT_SCRIPT  scripted input for testing, as in amiga_sdl.c,
 *                       with these differences: "click", "move", "down"
 *                       and "up" use screen coordinates and go to the
 *                       front-most window there (a GTK widget there is
 *                       clicked as GTK would); "menu" is replaced by
 *                       "pick <Menu>/<Item>[/<Sub-item>]" (labels as
 *                       shown, or #n for the n'th: "Lines/Style/#3"); "file <path>" answers an open file
 *                       chooser with that file, "file" alone cancels
 *                       it; "reply 1" or "reply 0" answers a message box
 *                       (AutoRequest(): positive or negative);
 *                       "dumpdialog <file.png>" writes the open message
 *                       box, file chooser, palette or font dialog;
 *                       "font <PostScript name> [<size>]" picks that
 *                       font (and size) in the font dialog, and "reply
 *                       1" or "reply 0" ends it (OK or Cancel);
 *                       "palette <n> [<r> <g> <b>]" picks colour n in
 *                       the palette dialog (and makes it r, g, b: 0 to
 *                       255), and "reply 1" or "reply 0" ends it (OK or
 *                       Cancel);
 *                       "dumpmenu <Menu>[/<Item>] <file.png>" writes
 *                       what a menu's items show; "size <w> <h>
 *                       [<title>]" resizes the first window, or the
 *                       one whose title has that text in it (as the
 *                       user would), to a picture area of w x h host
 *                       pixels;
 *                       "wheel <x> <y> up|down" turns the mouse wheel
 *                       there;
 *                       "dump" writes all
 *                       the windows at their places on the screen, at
 *                       the picture scale, as PNG if the name ends in
 *                       .png, else PPM. */
#undef min
#undef max
#include <gtk/gtk.h>
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <time.h>
#include "shim_backend.h"
#include "shim_internal.h"
#include <amiga_host.h>                 /* HOSTPOINTER_* */
#ifdef SHIM_HAVE_SYSTEM_FONTS
#include <cairo-ft.h>                   /* the font dialog's preview    */
#endif

static BOOL gtk_up = FALSE, gtk_failed = FALSE;
static int  scale = 0;                  /* picture multiplier, 0: not set */
static int  default_scale = 0;

/* One per screen (struct ShimScreen display) */
struct GScreen {
   int        sx, sy;                   /* host pixels per screen pixel */
   GdkCursor *cursor;                   /* SetPointer() sprite, or NULL */
};

/* A gadget shown as a GTK widget */
struct NGad {
   struct NGad   *next;
   struct NWin   *nw;
   struct Gadget *g;
   int            kind;
   GtkWidget     *w;                    /* NULL for labels only         */
   GtkWidget     *label[64];            /* its texts (not buttons)      */
   int            nlabel;
   GtkWidget     *frame[16];            /* a label's borders, as frames */
   int            nframe;
   int            x, y, wd, ht;         /* placed at (Amiga window px)  */
   int            pressed;              /* slider being dragged         */
   int            seen;
   int            ncycle;               /* cycle: choices in the combo  */
};

/* A host window */
struct NWin {
   struct NWin       *next;
   struct ShimWindow *sw;
   GtkWidget         *top, *box, *menubar, *fixed, *area;
   GtkAccelGroup     *accel;
   cairo_surface_t   *pic;
   int                iw, ih;           /* inner size, Amiga pixels     */
   int                sx, sy;           /* host pixels per Amiga pixel  */
                                        /* (1 in a WA_HostPixels one)   */
   int                ux, uy;           /* the same for Amiga windows:
                                           menu pictures                */
   int                transparent;      /* pen 0 shows the theme        */
   int                resizable;        /* WINDOWSIZING: the user may   */
   int                shown;            /* the area's size was set      */
   int                want_w, want_h;   /* the area's size, host px     */
   guint              size_idle;        /* applying want_w x want_h     */
   int                user_size;        /* in apply_size(): the user's  */
   int                gadgets_dirty;
   int                syncing;          /* setting widgets: no signals  */
   struct NGad       *gads;
   struct Menu       *strip;            /* menu bar built from this     */
   GPtrArray         *mitems;           /* GtkMenuItems of the bar      */
};

static struct NWin *windows = NULL;
static struct NWin *root = NULL;        /* the first window: the others
                                           stay above it               */
static int  host_focus = 0;             /* in a focus-in handler        */
static GtkWidget *file_dialog = NULL;   /* open file chooser (scripts)  */
static GtkWidget *msg_dialog = NULL;    /* open AutoRequest() (scripts) */
static GtkWidget *pal_dialog = NULL;    /* open palette dialog (scripts)*/
static GtkWidget *font_dialog = NULL;   /* open font dialog (scripts)   */
static char *file_answer = NULL;        /* a script's answer to it      */
/* The file chooser refuses GTK_RESPONSE_ACCEPT with nothing selected in
 * it: a script's answer has its own response */
#define SCRIPT_RESPONSE 1000

static void wait_hook(void);
static void wake_hook(void);
static void poll_hook(void);
static void sync_gadgets(struct NWin *n);
static void sync_menus(struct NWin *n);
static void build_menus(struct NWin *n);
static void compose(struct NWin *n);

/* ================================================================ */
/* Small helpers                                                     */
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

static guint32 now_ms(void)
{
   return((guint32)(g_get_monotonic_time() / 1000));
}

/* Latin-1 (Amiga text) to UTF-8; free with g_free() */
static char *utf8(const char *s)
{
   if(!s) return(g_strdup(""));
   return(g_convert(s, -1, "UTF-8", "ISO-8859-1", NULL, NULL, NULL));
}

/* UTF-8 to Latin-1, characters it does not have as '?' */
static char *latin1(const char *s)
{
   char *r = g_convert_with_fallback(s, -1, "ISO-8859-1", "UTF-8", "?",
                                     NULL, NULL, NULL);
   return(r ? r : g_strdup(""));
}

static struct ShimScreen *screen_of(struct ShimWindow *sw)
{
   return((struct ShimScreen *)sw->window.WScreen);
}

static struct NWin *nwin_of(struct Window *w)
{
   struct ShimWindow *sw = w ? shim_window_of(w) : NULL;
   return(sw ? (struct NWin *)sw->native : NULL);
}

/* ================================================================ */
/* Backend start and stop                                            */
/* ================================================================ */
BOOL shim_native(void)
{
   return(TRUE);
}

BOOL shim_backend_init(void)
{
   if(gtk_up) return(TRUE);
   if(gtk_failed) return(FALSE);
   if(!gtk_init_check(NULL, NULL))
   {
      fprintf(stderr, "amigashim: cannot open the display (GTK)\n");
      gtk_failed = TRUE;
      return(FALSE);
   }
   shim_exec_set_wait_hook(wait_hook, wake_hook);
   shim_exec_set_poll_hook(poll_hook);
   /* scripted runs: widgets show their new state at once */
   if(getenv("AMIGA_EVENT_SCRIPT"))
      g_object_set(gtk_settings_get_default(), "gtk-enable-animations",
                   FALSE, NULL);
   gtk_up = TRUE;
   atexit(shim_backend_quit);
   return(TRUE);
}

void shim_backend_quit(void)
{
   if(!gtk_up) return;
   gtk_up = FALSE;
   shim_exec_set_wait_hook(NULL, NULL);
   shim_exec_set_poll_hook(NULL);
}

BOOL shim_display_available(void)
{
   return(shim_backend_init());
}

void shim_display_set_scale(int k)
{
   default_scale = k < 1 ? 1 : k > 16 ? 16 : k;
}

/* Gadget text sizes follow the scale: about the height of the Amiga's
 * 8-pixel font, scaled */
static void install_css(void)
{
   static GtkCssProvider *css = NULL;
   char buf[2048];
   int  f = (int)(6.5 * scale + 0.5);
   if(f < 8) f = 8;
   if(!css)
   {
      css = gtk_css_provider_new();
      gtk_style_context_add_provider_for_screen(
         gdk_screen_get_default(), GTK_STYLE_PROVIDER(css),
         GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
   }
   snprintf(buf, sizeof(buf),
      ".amiga { font-size: %dpx; }\n"
      "button.amiga { padding: 0px 4px; min-height: 0px; min-width: 0px; }\n"
      "button.amiga label { padding: 0px; }\n"
      "entry.amiga { padding: 0px 3px; min-height: 0px; }\n"
      "combobox.amiga button { padding: 0px 4px; min-height: 0px; }\n"
      "combobox.amiga * { font-size: %dpx; }\n"
      "checkbutton.amiga, radiobutton.amiga { padding: 0px; min-height: 0px;"
      " }\n"
      "scale.amiga { padding: 0px 2px; min-height: 0px; }\n"
      "label.amiga { padding: 0px; }\n", f, f);
   gtk_css_provider_load_from_data(css, buf, -1, NULL);
}

/* The scale: AMIGA_SCALE, else the program's choice, else as large as
 * the screen (w x h desktop pixels at scale 1) fits the desktop's work
 * area (1 to 4) */
static void choose_scale_for(int w, int h)
{
   GdkDisplay  *d;
   GdkMonitor  *m;
   GdkRectangle r;
   int k = 1;

   if(scale) return;
   if(default_scale) k = default_scale;
   else if((d = gdk_display_get_default()) != NULL &&
           ((m = gdk_display_get_primary_monitor(d)) != NULL ||
            (m = gdk_display_get_monitor(d, 0)) != NULL))
   {
      int kw, kh;
      gdk_monitor_get_workarea(m, &r);
      kw = r.width / w;
      kh = r.height / h;
      k = kw < kh ? kw : kh;
      if(k < 1) k = 1;
      if(k > 4) k = 4;
   }
   scale = env_int("AMIGA_SCALE", k, 1, 16);
   install_css();
}

static void choose_scale(struct ShimScreen *s)
{
   choose_scale_for(s->screen.Width * s->xunit, s->screen.Height * s->yunit);
}

/* HostScale(): the scale chosen for a high-resolution, interlaced Amiga
 * screen (640 x 512, or 640 x 400 with AMIGA_DISPLAY=NTSC), which the
 * screen a program opens with host-pixel windows on it then keeps */
int shim_display_host_scale(void)
{
   const char *d = getenv("AMIGA_DISPLAY");
   if(!shim_backend_init()) return(1);
   choose_scale_for(640, d && !g_ascii_strcasecmp(d, "NTSC") ? 400 : 512);
   return(scale);
}

/* HostDisplaySize(): the monitor's work area */
void shim_display_host_size(int *w, int *h)
{
   GdkDisplay  *d;
   GdkMonitor  *m;
   GdkRectangle r;
   *w = *h = 0;
   if(!shim_backend_init()) return;
   if((d = gdk_display_get_default()) != NULL &&
      ((m = gdk_display_get_primary_monitor(d)) != NULL ||
       (m = gdk_display_get_monitor(d, 0)) != NULL))
   {
      gdk_monitor_get_workarea(m, &r);
      *w = r.width;
      *h = r.height;
   }
}

static int fine_width(struct ShimScreen *s)
{
   int k = scale * (s->xunit < s->yunit ? s->xunit : s->yunit);
   if(scale < 2 || (s->screen.ViewPort.Modes & HAM)) return(0);
   return(env_int("AMIGA_FINE", 1 + (k - 1) / 3, 0, 16));
}

/* ================================================================ */
/* Screens: no host window of their own                              */
/* ================================================================ */
BOOL shim_display_open(struct ShimScreen *s)
{
   struct GScreen *gs;
   int fw;
   if(!shim_backend_init()) return(FALSE);
   if(!(gs = calloc(1, sizeof(*gs)))) return(FALSE);
   choose_scale(s);
   gs->sx = scale * s->xunit;
   gs->sy = scale * s->yunit;
   /* A screen opened HostScale() times larger, for host-pixel windows,
      has Amiga windows (requesters) only in an Amiga-sized part, which
      is all the fine picture covers: the whole would be very large */
   if((fw = fine_width(s)) > 0)
      shim_fine_attach_part(&s->screen.BitMap, gs->sx, gs->sy, fw,
                            s->screen.Width >= 640 * scale ?
                               s->screen.Width / scale : 0,
                            s->screen.Height >= 400 * scale ?
                               s->screen.Height / scale : 0);
   /* antialiased text in host-pixel windows (shim_fine_rp()) */
   if(gs->sx > 1 || gs->sy > 1)
      shim_fine_attach(&s->screen.BitMap, 1, 1, 1);
   s->display = gs;
   shim_gfx_dirty = 1;
   return(TRUE);
}

void shim_display_close(struct ShimScreen *s)
{
   struct GScreen *gs = s->display;
   if(!gs) return;
   if(gs->cursor) g_object_unref(gs->cursor);
   shim_fine_detach(&s->screen.BitMap);
   free(gs);
   s->display = NULL;
}

/* The first window of a screen stands for the screen */
static struct NWin *screen_root(struct ShimScreen *s)
{
   struct NWin *n, *best = NULL;
   if(root && screen_of(root->sw) == s) return(root);
   for(n = windows; n; n = n->next)
      if(screen_of(n->sw) == s) best = n;
   return(best);
}

void shim_display_raise(struct ShimScreen *s)
{
   struct NWin *n = screen_root(s);
   if(n) gtk_window_present(GTK_WINDOW(n->top));
}

/* "Screen to back": minimise it (its other windows go with it) */
void shim_display_lower(struct ShimScreen *s)
{
   struct NWin *n = screen_root(s);
   if(n) gtk_window_iconify(GTK_WINDOW(n->top));
}

/* ================================================================ */
/* Pictures                                                          */
/* ================================================================ */
/* Is anything of window n's not a GTK widget? (then pen 0 is shown) */
static int all_native(struct NWin *n)
{
   struct Window *w = &n->sw->window;
   struct Gadget *g;
   int x, y, wd, ht, any = 0;
   for(g = w->FirstGadget; g; g = g->NextGadget)
   {
      int k = shim_gadget_kind(w, NULL, g);
      if(k == SHIM_GK_NONE)
      {
         shim_gadget_box(w, NULL, g, &x, &y, &wd, &ht);
         if(wd > 0 && ht > 0) return(0);
      }
      else if(k != SHIM_GK_LABEL)
         any = 1;
   }
   return(any);
}

static void compose(struct NWin *n)
{
   struct ShimWindow *sw = n->sw;
   struct Window     *w = &sw->window;
   struct ShimScreen *s = screen_of(sw);
   const struct BitMap *last = NULL;
   struct ShimFine   *f = NULL;
   guint32  argb[256];
   unsigned char *data;
   int      stride, x, y, i, j, z, sx = n->sx, sy = n->sy;
   int      ox = w->LeftEdge + w->BorderLeft, oy = w->TopEdge + w->BorderTop;
   int      ehb;

   if(!n->pic) return;
   for(i = 0; i < 256; i++)
      argb[i] = 0xFF000000u | shim_cm_rgb24(&s->colormap,
                                            i % s->colormap.Count);
   ehb = (s->screen.ViewPort.Modes & EXTRA_HALFBRITE) &&
         s->screen.BitMap.Depth == 6;
   if(ehb)
      for(i = 32; i < 64; i++)
         argb[i] = 0xFF000000u | ((argb[i - 32] >> 1) & 0x777777u);
   if(n->transparent) argb[0] = 0;
   /* in front of its own requesters, behind every other window */
   z = sw->layer.z + (sw->cover ? SHIM_Z_STEP - 1 : 0);

   cairo_surface_flush(n->pic);
   data   = cairo_image_surface_get_data(n->pic);
   stride = cairo_image_surface_get_stride(n->pic);
   for(y = 0; y < n->ih; y++)
      for(x = 0; x < n->iw; x++)
      {
         int bx = ox + x, by = oy + y;
         struct BitMap *bm = shim_screen_source(s, z, &bx, &by);
         guint32 *o = (guint32 *)(data + (size_t)y * sy * stride) + x * sx;
         if(bm != last)
         {
            last = bm;
            f = bm ? shim_fine_find(bm, sx, sy) : NULL;
         }
         if(!bm)
         {
            for(j = 0; j < sy; j++)
               for(i = 0; i < sx; i++)
                  ((guint32 *)((unsigned char *)o + (size_t)j * stride))[i] =
                     argb[0];
            continue;
         }
         if(f && bx < f->w && by < f->h && f->cell[(size_t)by * f->w + bx])
         {
            const UBYTE *p = f->pix + (size_t)by * sy * f->w * sx +
                             (size_t)bx * sx;
            size_t k = (size_t)(p - f->pix);
            for(j = 0; j < sy; j++, p += (size_t)f->w * sx,
                                    k += (size_t)f->w * sx)
               for(i = 0; i < sx; i++)
                  ((guint32 *)((unsigned char *)o + (size_t)j * stride))[i] =
                     f->mix[k + i] ? shim_fine_blend(argb[p[i]],
                                                     argb[f->under[k + i]],
                                                     f->mix[k + i])
                                   : argb[p[i]];
         }
         else
         {
            guint32 c = argb[shim_bm_get(bm, bx, by) & 0xFF];
            for(j = 0; j < sy; j++)
               for(i = 0; i < sx; i++)
                  ((guint32 *)((unsigned char *)o + (size_t)j * stride))[i] = c;
         }
      }
   cairo_surface_mark_dirty(n->pic);
   gtk_widget_queue_draw(n->area);
}

void shim_display_present(struct ShimScreen *s)
{
   struct NWin *n;
   for(n = windows; n; n = n->next)
      if(screen_of(n->sw) == s) compose(n);
}

static void present_all(void)
{
   struct NWin *n;
   for(n = windows; n; n = n->next)
   {
      if(n->gadgets_dirty) sync_gadgets(n);
      compose(n);
   }
   shim_gfx_dirty = 0;
}

static gboolean on_draw(GtkWidget *wd, cairo_t *cr, gpointer data)
{
   struct NWin *n = data;
   (void)wd;
   if(!n->pic) return(FALSE);
   if(n->resizable)
   {
      /* beyond the picture (the window is larger than the screen lets
         the Amiga window be): pen 0 */
      struct ShimScreen *s = screen_of(n->sw);
      guint32 c = shim_cm_rgb24(&s->colormap, 0);
      cairo_set_source_rgb(cr, ((c >> 16) & 0xFF) / 255.0,
                           ((c >> 8) & 0xFF) / 255.0, (c & 0xFF) / 255.0);
      cairo_paint(cr);
   }
   cairo_set_source_surface(cr, n->pic, 0, 0);
   cairo_paint(cr);
   return(FALSE);
}

/* A resizable window's area has a new size: the Amiga window takes it
 * (when GTK is done laying out) */
static gboolean apply_size(gpointer data)
{
   struct NWin   *n = data;
   struct Window *w = &n->sw->window;
   n->size_idle = 0;
   n->user_size = 1;
   shim_input_size(n->sw,
                   n->want_w / n->sx + w->BorderLeft + w->BorderRight,
                   n->want_h / n->sy + w->BorderTop + w->BorderBottom);
   n->user_size = 0;
   return(G_SOURCE_REMOVE);
}

static gboolean let_shrink(gpointer data);

static void on_area_size(GtkWidget *wd, GdkRectangle *a, gpointer data)
{
   struct NWin *n = data;
   (void)wd;
   if(!n->shown)
   {
      /* at its full size (a menu bar added after it opened may make the
         window grow first): from now on it may be made smaller */
      if(a->width >= n->iw * n->sx && a->height >= n->ih * n->sy &&
         !n->size_idle)
         n->size_idle = g_idle_add(let_shrink, n);
      return;
   }
   n->want_w = a->width;
   n->want_h = a->height;
   if((a->width / n->sx != n->iw || a->height / n->sy != n->ih) &&
      !n->size_idle)
      n->size_idle = g_idle_add(apply_size, n);
}

/* First shown at its full size; then the area may be made smaller */
static gboolean let_shrink(gpointer data)
{
   struct NWin   *n = data;
   struct Window *w = &n->sw->window;
   GtkWidget     *wd = n->area;
   int mw, mh;
   n->size_idle = 0;
   mw = (w->MinWidth  ? w->MinWidth  : w->Width) - w->BorderLeft -
        w->BorderRight;
   mh = (w->MinHeight ? w->MinHeight : w->Height) - w->BorderTop -
        w->BorderBottom;
   if(mw < 1) mw = 1;
   if(mh < 1) mh = 1;
   if(mw > n->iw) mw = n->iw;
   if(mh > n->ih) mh = n->ih;
   n->want_w = gtk_widget_get_allocated_width(wd);
   n->want_h = gtk_widget_get_allocated_height(wd);
   gtk_widget_set_size_request(wd, mw * n->sx, mh * n->sy);
   n->shown = 1;
   return(G_SOURCE_REMOVE);
}

static void place(struct NWin *n);

/* The Amiga window has a new size or place: a picture to match, and
 * the host window made to fit when the program changed it (the first
 * window stays where the desktop has it; the others keep their places
 * relative to it) */
void shim_native_window_size(struct ShimWindow *sw)
{
   struct NWin   *n = sw ? sw->native : NULL;
   struct Window *w = sw ? &sw->window : NULL;
   int iw, ih;
   if(!n) return;
   iw = w->Width - w->BorderLeft - w->BorderRight;
   ih = w->Height - w->BorderTop - w->BorderBottom;
   if(iw < 1) iw = 1;
   if(ih < 1) ih = 1;
   if(iw != n->iw || ih != n->ih)
   {
      cairo_surface_destroy(n->pic);
      n->iw  = iw;
      n->ih  = ih;
      n->pic = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, iw * n->sx,
                                          ih * n->sy);
   }
   if(!n->resizable)
      gtk_widget_set_size_request(n->area, iw * n->sx, ih * n->sy);
   else if(n->shown && !n->user_size &&
           (n->want_w / n->sx != iw || n->want_h / n->sy != ih))
   {
      /* not the user's size (the program's, or a limit) */
      int tw, th;
      gtk_window_get_size(GTK_WINDOW(n->top), &tw, &th);
      gtk_window_resize(GTK_WINDOW(n->top), tw + iw * n->sx - n->want_w,
                        th + ih * n->sy - n->want_h);
   }
   /* where the user has a window, it stays */
   if(n != root && !n->user_size) place(n);
   n->gadgets_dirty = 1;
   compose(n);
}

/* ================================================================ */
/* Pointer                                                           */
/* ================================================================ */
static void apply_cursor(struct NWin *n)
{
   struct GScreen *gs = screen_of(n->sw)->display;
   GdkWindow *gw = gtk_widget_get_window(n->top);
   if(gw) gdk_window_set_cursor(gw, gs ? gs->cursor : NULL);
   gw = gtk_widget_get_window(n->area);
   if(gw) gdk_window_set_cursor(gw, gs ? gs->cursor : NULL);
}

/* The sprite (see amiga_sdl.c), each sprite pixel one screen pixel at
 * the picture scale */
void shim_display_pointer(struct ShimScreen *s, UWORD *data, int height,
                          int width, int xoff, int yoff, int kind)
{
   struct GScreen *gs = s ? s->display : NULL;
   struct NWin *n;
   cairo_surface_t *surf;
   unsigned char *pix;
   int k, x, y, i, j, stride;

   if(!gs) return;
   if(gs->cursor) g_object_unref(gs->cursor);
   gs->cursor = NULL;
   if(kind)
   {
      /* the desktop's own, from its cursor theme */
      gs->cursor = gdk_cursor_new_from_name(gdk_display_get_default(),
                                            kind == HOSTPOINTER_WAIT
                                            ? "wait" : "crosshair");
      if(!gs->cursor)
         gs->cursor = gdk_cursor_new_for_display(gdk_display_get_default(),
                                                 kind == HOSTPOINTER_WAIT
                                                 ? GDK_WATCH : GDK_CROSSHAIR);
   }
   else if(data && height > 0)
   {
      if(width > 16) width = 16;
      k = scale;                     /* near the size of desktop cursors */
      if(k < 1) k = 1;
      surf = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, width * k,
                                        height * k);
      pix = cairo_image_surface_get_data(surf);
      stride = cairo_image_surface_get_stride(surf);
      for(y = 0; y < height; y++)
         for(x = 0; x < width; x++)
         {
            UWORD p0 = data[2 + 2 * y], p1 = data[3 + 2 * y];
            int   c = ((p0 >> (15 - x)) & 1) | (((p1 >> (15 - x)) & 1) << 1);
            guint32 v = 0;
            if(c)
               v = 0xFF000000u | (s->colormap.Count > 16 + c
                                  ? shim_cm_rgb24(&s->colormap, 16 + c) : 0);
            for(j = 0; j < k; j++)
               for(i = 0; i < k; i++)
                  ((guint32 *)(pix + (size_t)(y * k + j) * stride))
                     [x * k + i] = v;
         }
      cairo_surface_mark_dirty(surf);
      gs->cursor = gdk_cursor_new_from_surface(gdk_display_get_default(),
                                               surf, -xoff * k, -yoff * k);
      cairo_surface_destroy(surf);
   }
   for(n = windows; n; n = n->next)
      if(screen_of(n->sw) == s) apply_cursor(n);
}

/* ================================================================ */
/* Input                                                             */
/* ================================================================ */
static UWORD buttons_qual = 0;

static UWORD qualifiers(guint state)
{
   UWORD q = buttons_qual;
   if(state & GDK_SHIFT_MASK)   q |= IEQUALIFIER_LSHIFT;
   if(state & GDK_LOCK_MASK)    q |= IEQUALIFIER_CAPSLOCK;
   if(state & GDK_CONTROL_MASK) q |= IEQUALIFIER_CONTROL;
   if(state & GDK_MOD1_MASK)    q |= IEQUALIFIER_LALT;
   if(state & (GDK_SUPER_MASK | GDK_MOD4_MASK)) q |= IEQUALIFIER_LCOMMAND;
   return(q);
}

/* Host pixels in the picture -> screen pixels */
static void to_screen(struct NWin *n, double hx, double hy, int *x, int *y)
{
   struct Window *w = &n->sw->window;
   int ax = (int)(hx / n->sx), ay = (int)(hy / n->sy);
   if(ax < 0) ax = 0;
   if(ay < 0) ay = 0;
   if(ax >= n->iw) ax = n->iw - 1;
   if(ay >= n->ih) ay = n->ih - 1;
   *x = w->LeftEdge + w->BorderLeft + ax;
   *y = w->TopEdge + w->BorderTop + ay;
}

static gboolean on_button(GtkWidget *wd, GdkEventButton *e, gpointer data)
{
   struct NWin *n = data;
   BOOL  down = e->type == GDK_BUTTON_PRESS;
   int   b = e->button == 1 ? SHIM_LBUTTON : e->button == 3 ? SHIM_RBUTTON : 0;
   UWORD bit = b == SHIM_LBUTTON ? IEQUALIFIER_LEFTBUTTON
                                 : IEQUALIFIER_RBUTTON;
   int   x, y;

   if(!b || (e->type != GDK_BUTTON_PRESS && e->type != GDK_BUTTON_RELEASE))
      return(TRUE);
   if(down)
   {
      buttons_qual |= bit;
      gtk_widget_grab_focus(wd);
   }
   else buttons_qual &= (UWORD)~bit;
   to_screen(n, e->x, e->y, &x, &y);
   shim_input_target(n->sw);
   shim_input_button(screen_of(n->sw), b, down, x, y, qualifiers(e->state));
   shim_input_target(NULL);
   return(TRUE);
}

static gboolean on_motion(GtkWidget *wd, GdkEventMotion *e, gpointer data)
{
   struct NWin *n = data;
   int x, y;
   (void)wd;
   to_screen(n, e->x, e->y, &x, &y);
   shim_input_target(n->sw);
   shim_input_mouse(screen_of(n->sw), x, y, qualifiers(e->state));
   shim_input_target(NULL);
   return(TRUE);
}

static gboolean on_scroll(GtkWidget *wd, GdkEventScroll *e, gpointer data)
{
   struct NWin *n = data;
   struct ShimScreen *s = screen_of(n->sw);
   UWORD k;
   (void)wd;
   /* As the NewMouse driver: raw keys 0x7A (up) and 0x7B (down) */
   if(e->direction == GDK_SCROLL_UP) k = 0x7A;
   else if(e->direction == GDK_SCROLL_DOWN) k = 0x7B;
   else if(e->direction == GDK_SCROLL_SMOOTH && e->delta_y != 0)
      k = e->delta_y < 0 ? 0x7A : 0x7B;
   else return(TRUE);
   /* Over a console: it scrolls */
   shim_input_target(n->sw);
   if(shim_input_wheel(s, k == 0x7A))
   {
      shim_input_target(NULL);
      return(TRUE);
   }
   shim_input_target(NULL);
   shim_input_activate(n->sw);
   shim_input_key(s, k, 0, qualifiers(e->state));
   shim_input_key(s, (UWORD)(k | IECODE_UP_PREFIX), 0, qualifiers(e->state));
   return(TRUE);
}

/* Amiga raw key codes for host keys (by key symbol, US positions) */
static int rawkey_of(guint keyval)
{
   static const struct { guint k; UBYTE raw; } map[] = {
      {GDK_KEY_grave, 0x00}, {GDK_KEY_1, 0x01}, {GDK_KEY_2, 0x02},
      {GDK_KEY_3, 0x03}, {GDK_KEY_4, 0x04}, {GDK_KEY_5, 0x05},
      {GDK_KEY_6, 0x06}, {GDK_KEY_7, 0x07}, {GDK_KEY_8, 0x08},
      {GDK_KEY_9, 0x09}, {GDK_KEY_0, 0x0A}, {GDK_KEY_minus, 0x0B},
      {GDK_KEY_equal, 0x0C}, {GDK_KEY_backslash, 0x0D},
      {GDK_KEY_q, 0x10}, {GDK_KEY_w, 0x11}, {GDK_KEY_e, 0x12},
      {GDK_KEY_r, 0x13}, {GDK_KEY_t, 0x14}, {GDK_KEY_y, 0x15},
      {GDK_KEY_u, 0x16}, {GDK_KEY_i, 0x17}, {GDK_KEY_o, 0x18},
      {GDK_KEY_p, 0x19}, {GDK_KEY_bracketleft, 0x1A},
      {GDK_KEY_bracketright, 0x1B},
      {GDK_KEY_a, 0x20}, {GDK_KEY_s, 0x21}, {GDK_KEY_d, 0x22},
      {GDK_KEY_f, 0x23}, {GDK_KEY_g, 0x24}, {GDK_KEY_h, 0x25},
      {GDK_KEY_j, 0x26}, {GDK_KEY_k, 0x27}, {GDK_KEY_l, 0x28},
      {GDK_KEY_semicolon, 0x29}, {GDK_KEY_apostrophe, 0x2A},
      {GDK_KEY_z, 0x31}, {GDK_KEY_x, 0x32}, {GDK_KEY_c, 0x33},
      {GDK_KEY_v, 0x34}, {GDK_KEY_b, 0x35}, {GDK_KEY_n, 0x36},
      {GDK_KEY_m, 0x37}, {GDK_KEY_comma, 0x38}, {GDK_KEY_period, 0x39},
      {GDK_KEY_slash, 0x3A}, {GDK_KEY_space, 0x40},
      {GDK_KEY_BackSpace, 0x41}, {GDK_KEY_Tab, 0x42},
      {GDK_KEY_ISO_Left_Tab, 0x42}, {GDK_KEY_KP_Enter, 0x43},
      {GDK_KEY_Return, 0x44}, {GDK_KEY_Escape, 0x45},
      {GDK_KEY_Delete, 0x46}, {GDK_KEY_KP_Subtract, 0x4A},
      {GDK_KEY_Up, 0x4C}, {GDK_KEY_Down, 0x4D}, {GDK_KEY_Right, 0x4E},
      {GDK_KEY_Left, 0x4F},
      {GDK_KEY_F1, 0x50}, {GDK_KEY_F2, 0x51}, {GDK_KEY_F3, 0x52},
      {GDK_KEY_F4, 0x53}, {GDK_KEY_F5, 0x54}, {GDK_KEY_F6, 0x55},
      {GDK_KEY_F7, 0x56}, {GDK_KEY_F8, 0x57}, {GDK_KEY_F9, 0x58},
      {GDK_KEY_F10, 0x59}, {GDK_KEY_F11, 0x5F}, {GDK_KEY_Help, 0x5F},
      {GDK_KEY_KP_0, 0x0F}, {GDK_KEY_KP_1, 0x1D}, {GDK_KEY_KP_2, 0x1E},
      {GDK_KEY_KP_3, 0x1F}, {GDK_KEY_KP_4, 0x2D}, {GDK_KEY_KP_5, 0x2E},
      {GDK_KEY_KP_6, 0x2F}, {GDK_KEY_KP_7, 0x3D}, {GDK_KEY_KP_8, 0x3E},
      {GDK_KEY_KP_9, 0x3F}, {GDK_KEY_KP_Decimal, 0x3C},
      {GDK_KEY_KP_Add, 0x5E}, {GDK_KEY_KP_Multiply, 0x5D},
      {GDK_KEY_KP_Divide, 0x5C},
      {GDK_KEY_Shift_L, 0x60}, {GDK_KEY_Shift_R, 0x61},
      {GDK_KEY_Caps_Lock, 0x62}, {GDK_KEY_Control_L, 0x63},
      {GDK_KEY_Control_R, 0x63}, {GDK_KEY_Alt_L, 0x64},
      {GDK_KEY_Alt_R, 0x65}, {GDK_KEY_Super_L, 0x66},
      {GDK_KEY_Super_R, 0x67},
   };
   size_t i;
   keyval = gdk_keyval_to_lower(keyval);
   for(i = 0; i < sizeof(map) / sizeof(map[0]); i++)
      if(map[i].k == keyval) return(map[i].raw);
   switch(keyval)                       /* shifted symbols */
   {
   case GDK_KEY_exclam: return(0x01);      case GDK_KEY_at: return(0x02);
   case GDK_KEY_numbersign: return(0x03);  case GDK_KEY_dollar: return(0x04);
   case GDK_KEY_percent: return(0x05);     case GDK_KEY_asciicircum: return(0x06);
   case GDK_KEY_ampersand: return(0x07);   case GDK_KEY_asterisk: return(0x08);
   case GDK_KEY_parenleft: return(0x09);   case GDK_KEY_parenright: return(0x0A);
   case GDK_KEY_underscore: return(0x0B);  case GDK_KEY_plus: return(0x0C);
   case GDK_KEY_bar: return(0x0D);         case GDK_KEY_braceleft: return(0x1A);
   case GDK_KEY_braceright: return(0x1B);  case GDK_KEY_colon: return(0x29);
   case GDK_KEY_quotedbl: return(0x2A);    case GDK_KEY_less: return(0x38);
   case GDK_KEY_greater: return(0x39);     case GDK_KEY_question: return(0x3A);
   case GDK_KEY_asciitilde: return(0x00);
   default: break;
   }
   return(-1);
}

static UBYTE ascii_of(guint keyval)
{
   gunichar u;
   switch(keyval)
   {
   case GDK_KEY_Return: case GDK_KEY_KP_Enter: return(13);
   case GDK_KEY_BackSpace: return(8);
   case GDK_KEY_Tab: case GDK_KEY_ISO_Left_Tab: return(9);
   case GDK_KEY_Escape: return(27);
   case GDK_KEY_Delete: return(127);
   default: break;
   }
   u = gdk_keyval_to_unicode(keyval);
   return(u >= 32 && u < 256 && u != 127 ? (UBYTE)u : 0);
}

/* Keys GTK did not use (connected after its own handler) */
static gboolean on_key(GtkWidget *wd, GdkEventKey *e, gpointer data)
{
   struct NWin *n = data;
   struct ShimScreen *s = screen_of(n->sw);
   int   raw = rawkey_of(e->keyval);
   UWORD q = qualifiers(e->state);
   (void)wd;
   if(raw < 0) return(FALSE);
   shim_input_activate(n->sw);
   if(e->type == GDK_KEY_RELEASE)
      shim_input_key(s, (UWORD)(raw | IECODE_UP_PREFIX), 0, q);
   else
      shim_input_key(s, (UWORD)raw, ascii_of(e->keyval), q);
   return(TRUE);
}

static gboolean on_focus_in(GtkWidget *wd, GdkEventFocus *e, gpointer data)
{
   struct NWin *n = data;
   (void)wd; (void)e;
   host_focus = 1;
   shim_input_activate(n->sw);
   host_focus = 0;
   return(FALSE);
}

static gboolean on_delete(GtkWidget *wd, GdkEvent *e, gpointer data)
{
   struct NWin *n = data;
   struct Window *w = &n->sw->window;
   (void)wd; (void)e;
   if(w->Flags & WINDOWCLOSE)
   {
      shim_input_activate(n->sw);
      shim_idcmp(w, CLOSEWINDOW, 0, 0, NULL);
   }
   return(TRUE);                        /* the program closes it */
}

/* ================================================================ */
/* Windows                                                           */
/* ================================================================ */
/* Place a new window where it is on the Amiga screen relative to the
 * first window, allowing for the title bar the desktop adds */
static void place(struct NWin *n)
{
   struct Window *w = &n->sw->window, *rw;
   GdkWindow *ra, *rt;
   GdkRectangle frame;
   int ax, ay, cx, cy, deco = 0, x, y;

   if(!root || root == n || !(ra = gtk_widget_get_window(root->area)) ||
      !(rt = gtk_widget_get_window(root->top)))
   {
      gtk_window_set_position(GTK_WINDOW(n->top), GTK_WIN_POS_CENTER);
      return;
   }
   rw = &root->sw->window;
   gdk_window_get_origin(ra, &ax, &ay);           /* root's picture  */
   gdk_window_get_origin(rt, &cx, &cy);           /* root's client   */
   gdk_window_get_frame_extents(rt, &frame);
   deco = cy - frame.y;
   if(deco < 0 || deco > 200) deco = 0;
   /* each window's offset in its own pixels: an Amiga window's at the
      scale it is shown at, a host-pixel one's as it is */
   x = ax + (w->LeftEdge + w->BorderLeft - rw->LeftEdge - rw->BorderLeft) *
            n->sx - (cx - frame.x);
   y = ay + (w->TopEdge + w->BorderTop - rw->TopEdge - rw->BorderTop) *
            n->sy - deco;
   if(w->MenuStrip) y -= 24;
   gtk_window_move(GTK_WINDOW(n->top), x, y);
}

void shim_native_window_open(struct ShimWindow *sw)
{
   struct Window     *w = &sw->window;
   struct ShimScreen *s = screen_of(sw);
   struct GScreen    *gs = s->display;
   struct NWin       *n;
   char *title;

   if(!gtk_up || !gs || sw->native) return;
   if(!(n = calloc(1, sizeof(*n)))) return;
   n->sw = sw;
   sw->native = n;
   n->ux = gs->sx;
   n->uy = gs->sy;
   n->sx = sw->layer.host ? 1 : gs->sx;
   n->sy = sw->layer.host ? 1 : gs->sy;
   n->iw = w->Width - w->BorderLeft - w->BorderRight;
   n->ih = w->Height - w->BorderTop - w->BorderBottom;
   if(n->iw < 1) n->iw = 1;
   if(n->ih < 1) n->ih = 1;
   n->mitems = g_ptr_array_new();
   n->pic = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, n->iw * n->sx,
                                       n->ih * n->sy);

   n->top = gtk_window_new(GTK_WINDOW_TOPLEVEL);
   title = utf8(w->Title ? (const char *)w->Title
                         : s->screen.DefaultTitle
                           ? (const char *)s->screen.DefaultTitle
                           : g_get_prgname());
   gtk_window_set_title(GTK_WINDOW(n->top), title ? title : "");
   g_free(title);
   n->resizable = (w->Flags & WINDOWSIZING) != 0;
   gtk_window_set_resizable(GTK_WINDOW(n->top), n->resizable);
   gtk_window_set_deletable(GTK_WINDOW(n->top),
                            (w->Flags & WINDOWCLOSE) != 0);
   if(root && screen_of(root->sw) == s)
   {
      gtk_window_set_transient_for(GTK_WINDOW(n->top), GTK_WINDOW(root->top));
      gtk_window_set_destroy_with_parent(GTK_WINDOW(n->top), TRUE);
   }
   n->accel = gtk_accel_group_new();
   gtk_window_add_accel_group(GTK_WINDOW(n->top), n->accel);

   n->box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
   gtk_container_add(GTK_CONTAINER(n->top), n->box);
   n->menubar = gtk_menu_bar_new();
   gtk_widget_set_no_show_all(n->menubar, TRUE);
   gtk_box_pack_start(GTK_BOX(n->box), n->menubar, FALSE, FALSE, 0);
   n->fixed = gtk_fixed_new();
   n->area = gtk_drawing_area_new();
   if(n->resizable)
   {
      /* the picture fills the window, the gadgets over it */
      GtkWidget *ov = gtk_overlay_new();
      gtk_box_pack_start(GTK_BOX(n->box), ov, TRUE, TRUE, 0);
      gtk_container_add(GTK_CONTAINER(ov), n->area);
      gtk_overlay_add_overlay(GTK_OVERLAY(ov), n->fixed);
      gtk_overlay_set_overlay_pass_through(GTK_OVERLAY(ov), n->fixed, TRUE);
      gtk_widget_set_halign(n->fixed, GTK_ALIGN_START);
      gtk_widget_set_valign(n->fixed, GTK_ALIGN_START);
      g_signal_connect(n->area, "size-allocate", G_CALLBACK(on_area_size), n);
   }
   else
      gtk_box_pack_start(GTK_BOX(n->box), n->fixed, FALSE, FALSE, 0);
   gtk_widget_set_size_request(n->area, n->iw * n->sx, n->ih * n->sy);
   gtk_widget_set_can_focus(n->area, TRUE);
   gtk_widget_add_events(n->area, GDK_BUTTON_PRESS_MASK |
                         GDK_BUTTON_RELEASE_MASK | GDK_POINTER_MOTION_MASK |
                         GDK_SCROLL_MASK | GDK_SMOOTH_SCROLL_MASK);
   if(!n->resizable) gtk_fixed_put(GTK_FIXED(n->fixed), n->area, 0, 0);
   g_signal_connect(n->area, "draw", G_CALLBACK(on_draw), n);
   g_signal_connect(n->area, "button-press-event", G_CALLBACK(on_button), n);
   g_signal_connect(n->area, "button-release-event", G_CALLBACK(on_button), n);
   g_signal_connect(n->area, "motion-notify-event", G_CALLBACK(on_motion), n);
   g_signal_connect(n->area, "scroll-event", G_CALLBACK(on_scroll), n);
   g_signal_connect_after(n->top, "key-press-event", G_CALLBACK(on_key), n);
   g_signal_connect_after(n->top, "key-release-event", G_CALLBACK(on_key), n);
   g_signal_connect(n->top, "focus-in-event", G_CALLBACK(on_focus_in), n);
   g_signal_connect(n->top, "delete-event", G_CALLBACK(on_delete), n);

   n->next = windows;
   windows = n;
   if(!root) root = n;

   if(w->MenuStrip) build_menus(n);
   n->gadgets_dirty = 1;
   sync_gadgets(n);
   place(n);
   gtk_widget_show_all(n->top);
   gtk_widget_grab_focus(n->area);
   apply_cursor(n);
   compose(n);
   shim_native_window_state(w);
}

static void free_gad(struct NGad *ng)
{
   int i;
   if(ng->w) gtk_widget_destroy(ng->w);
   for(i = 0; i < ng->nlabel; i++) gtk_widget_destroy(ng->label[i]);
   for(i = 0; i < ng->nframe; i++) gtk_widget_destroy(ng->frame[i]);
   free(ng);
}

void shim_native_window_close(struct ShimWindow *sw)
{
   struct NWin *n = sw ? sw->native : NULL, **pp;
   if(!n) return;
   sw->native = NULL;
   for(pp = &windows; *pp; pp = &(*pp)->next)
      if(*pp == n) { *pp = n->next; break; }
   if(root == n)
   {
      struct NWin *o;
      root = windows;
      /* the others no longer belong to it */
      for(o = windows; o; o = o->next)
         gtk_window_set_transient_for(GTK_WINDOW(o->top),
                                      o == root ? NULL
                                                : GTK_WINDOW(root->top));
   }
   n->syncing = 1;
   if(n->size_idle) g_source_remove(n->size_idle);
   while(n->gads)
   {
      struct NGad *ng = n->gads;
      n->gads = ng->next;
      free_gad(ng);
   }
   g_ptr_array_free(n->mitems, TRUE);
   gtk_widget_destroy(n->top);
   g_object_unref(n->accel);
   cairo_surface_destroy(n->pic);
   free(n);
}

void shim_native_window_activate(struct ShimWindow *sw)
{
   struct NWin *n = sw ? sw->native : NULL;
   if(!n || host_focus) return;
   gtk_window_present(GTK_WINDOW(n->top));
}

/* A window with a requester up takes no input (as on the Amiga) */
void shim_native_window_state(struct Window *w)
{
   struct NWin *n = nwin_of(w);
   if(!n) return;
   gtk_widget_set_sensitive(n->box, w->FirstRequest == NULL);
   /* a size the user gave it while it could not change */
   if(!w->FirstRequest && n->resizable && n->shown && !n->size_idle &&
      (n->want_w / n->sx != n->iw || n->want_h / n->sy != n->ih))
      n->size_idle = g_idle_add(apply_size, n);
}

/* ================================================================ */
/* Menus                                                             */
/* ================================================================ */
/* The text of an item: its first IntuiText, without the padding and
 * the '»' STSLib puts before a sub-menu's items */
static char *item_label(struct MenuItem *it)
{
   struct IntuiText *t;
   char  buf[256], *p;
   size_t n;
   if(!(it->Flags & ITEMTEXT)) return(NULL);
   for(t = it->ItemFill; t && !t->IText; t = t->NextText) ;
   if(!t) return(g_strdup(""));
   snprintf(buf, sizeof(buf), "%s", (const char *)t->IText);
   n = strlen(buf);
   while(n && (buf[n - 1] == ' ' || (unsigned char)buf[n - 1] == 0xBB))
      buf[--n] = 0;
   for(p = buf; *p == ' '; p++) ;
   return(utf8(p));
}

/* An Image as a picture, in the screen's colours */
static GtkWidget *image_widget(struct ShimScreen *s, struct Image *im,
                               int sx, int sy)
{
   cairo_surface_t *surf;
   unsigned char   *pix;
   GtkWidget       *wd;
   int stride, x, y, i, j, words, p;
   if(!im || im->Width <= 0 || im->Height <= 0 || !im->ImageData)
      return(NULL);
   words = (im->Width + 15) / 16;
   surf = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, im->Width * sx,
                                     im->Height * sy);
   pix = cairo_image_surface_get_data(surf);
   stride = cairo_image_surface_get_stride(surf);
   for(y = 0; y < im->Height; y++)
      for(x = 0; x < im->Width; x++)
      {
         int pen = 0, bit = 0;
         guint32 c;
         for(p = 0; p < im->Depth && p < 8; p++)
            if(im->PlanePick & (1 << p))
            {
               UWORD wv = im->ImageData[(bit * im->Height + y) * words +
                                        x / 16];
               if(wv & (0x8000 >> (x & 15))) pen |= 1 << p;
               bit++;
            }
            else if(im->PlaneOnOff & (1 << p))
               pen |= 1 << p;
         c = pen ? 0xFF000000u | shim_cm_rgb24(&s->colormap,
                                               pen % s->colormap.Count) : 0;
         for(j = 0; j < sy; j++)
            for(i = 0; i < sx; i++)
               ((guint32 *)(pix + (size_t)(y * sy + j) * stride))
                  [x * sx + i] = c;
      }
   cairo_surface_mark_dirty(surf);
   wd = gtk_image_new_from_surface(surf);
   cairo_surface_destroy(surf);
   return(wd);
}

static void on_menu_item(GtkMenuItem *mi, gpointer data)
{
   struct NWin     *n = data;
   struct Menu     *mu = g_object_get_data(G_OBJECT(mi), "amiga-menu");
   struct MenuItem *it = g_object_get_data(G_OBJECT(mi), "amiga-item");
   struct MenuItem *sub = g_object_get_data(G_OBJECT(mi), "amiga-sub");
   if(n->syncing) return;
   shim_input_activate(n->sw);
   shim_menu_select(&n->sw->window, mu, it, sub, 0);
   sync_menus(n);
}

/* Before a menu is shown: its items as the program has left them */
static void on_menu_title(GtkMenuItem *mi, gpointer data)
{
   (void)mi;
   sync_menus(data);
}

static GtkWidget *menu_item(struct NWin *n, struct Menu *mu,
                            struct MenuItem *it, struct MenuItem *sub)
{
   struct MenuItem *x = sub ? sub : it;
   GtkWidget *mi, *img = NULL;
   char *label = item_label(x);

   if(label && (!*label || strspn(label, "-_=") == strlen(label)) &&
      !x->SubItem)
   {
      g_free(label);
      return(gtk_separator_menu_item_new());
   }
   if(!label)
      img = image_widget(screen_of(n->sw), (struct Image *)x->ItemFill,
                         n->ux, n->uy);
   if(x->Flags & CHECKIT)
   {
      mi = label ? gtk_check_menu_item_new_with_label(label)
                 : gtk_check_menu_item_new();
      if(x->MutualExclude)
         gtk_check_menu_item_set_draw_as_radio(GTK_CHECK_MENU_ITEM(mi), TRUE);
   }
   else
      mi = label ? gtk_menu_item_new_with_label(label) : gtk_menu_item_new();
   if(img) gtk_container_add(GTK_CONTAINER(mi), img);
   g_free(label);
   g_object_set_data(G_OBJECT(mi), "amiga-menu", mu);
   g_object_set_data(G_OBJECT(mi), "amiga-item", it);
   g_object_set_data(G_OBJECT(mi), "amiga-sub", sub);
   g_ptr_array_add(n->mitems, mi);
   if((x->Flags & COMMSEQ) && x->Command)
      gtk_widget_add_accelerator(mi, "activate", n->accel,
                                 gdk_unicode_to_keyval(
                                    (guint)tolower((unsigned char)x->Command)),
                                 GDK_CONTROL_MASK, GTK_ACCEL_VISIBLE);
   if(!x->SubItem)
      g_signal_connect(mi, "activate", G_CALLBACK(on_menu_item), n);
   return(mi);
}

static void build_menus(struct NWin *n)
{
   struct Window *w = &n->sw->window;
   struct Menu   *mu;
   GList *kids, *l;

   n->syncing = 1;
   kids = gtk_container_get_children(GTK_CONTAINER(n->menubar));
   for(l = kids; l; l = l->next) gtk_widget_destroy(l->data);
   g_list_free(kids);
   g_ptr_array_set_size(n->mitems, 0);
   /* a fresh accelerator group for the new items */
   gtk_window_remove_accel_group(GTK_WINDOW(n->top), n->accel);
   g_object_unref(n->accel);
   n->accel = gtk_accel_group_new();
   gtk_window_add_accel_group(GTK_WINDOW(n->top), n->accel);

   n->strip = w->MenuStrip;
   for(mu = w->MenuStrip; mu; mu = mu->NextMenu)
   {
      char *name = utf8((const char *)mu->MenuName);
      GtkWidget *title = gtk_menu_item_new_with_label(name ? name : "");
      GtkWidget *menu = gtk_menu_new();
      struct MenuItem *it;
      g_free(name);
      g_object_set_data(G_OBJECT(title), "amiga-menu", mu);
      g_ptr_array_add(n->mitems, title);
      gtk_menu_set_accel_group(GTK_MENU(menu), n->accel);
      for(it = mu->FirstItem; it; it = it->NextItem)
      {
         GtkWidget *mi = menu_item(n, mu, it, NULL);
         if(it->SubItem)
         {
            GtkWidget *subm = gtk_menu_new();
            struct MenuItem *sub;
            gtk_menu_set_accel_group(GTK_MENU(subm), n->accel);
            for(sub = it->SubItem; sub; sub = sub->NextItem)
               gtk_menu_shell_append(GTK_MENU_SHELL(subm),
                                     menu_item(n, mu, it, sub));
            gtk_menu_item_set_submenu(GTK_MENU_ITEM(mi), subm);
         }
         gtk_menu_shell_append(GTK_MENU_SHELL(menu), mi);
      }
      gtk_menu_item_set_submenu(GTK_MENU_ITEM(title), menu);
      g_signal_connect(title, "activate", G_CALLBACK(on_menu_title), n);
      gtk_menu_shell_append(GTK_MENU_SHELL(n->menubar), title);
      gtk_widget_show_all(title);
   }
   if(w->MenuStrip) gtk_widget_show(n->menubar);
   else gtk_widget_hide(n->menubar);
   n->syncing = 0;
   sync_menus(n);
}

/* Enabled and checked as the Amiga structures say */
static void sync_menus(struct NWin *n)
{
   guint i;
   n->syncing = 1;
   for(i = 0; i < n->mitems->len; i++)
   {
      GtkWidget       *mi = g_ptr_array_index(n->mitems, i);
      struct Menu     *mu = g_object_get_data(G_OBJECT(mi), "amiga-menu");
      struct MenuItem *it = g_object_get_data(G_OBJECT(mi), "amiga-item");
      struct MenuItem *sub = g_object_get_data(G_OBJECT(mi), "amiga-sub");
      struct MenuItem *x = sub ? sub : it;
      BOOL on = mu && (mu->Flags & MENUENABLED);
      if(it) on = on && (it->Flags & ITEMENABLED);
      if(sub) on = on && (sub->Flags & ITEMENABLED);
      gtk_widget_set_sensitive(mi, on);
      if(x && GTK_IS_CHECK_MENU_ITEM(mi))
         gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(mi),
                                        (x->Flags & CHECKED) != 0);
   }
   n->syncing = 0;
}

void shim_native_menus(struct Window *w)
{
   struct NWin *n = nwin_of(w);
   if(!n) return;
   if(n->strip != w->MenuStrip) build_menus(n);
   else sync_menus(n);
}

/* ================================================================ */
/* Gadgets                                                           */
/* ================================================================ */
static struct NGad *find_gad(struct NWin *n, struct Gadget *g)
{
   struct NGad *ng;
   for(ng = n->gads; ng; ng = ng->next)
      if(ng->g == g) return(ng);
   return(NULL);
}

static void on_click(GtkWidget *b, gpointer data)
{
   struct NGad *ng = data;
   struct NWin *n = ng->nw;
   if(n->syncing) return;
   /* A radio button: only the one turned on is clicked on the Amiga.
      GTK also "clicks" the one it turns off, and the one already on if
      it is clicked again; passed on, each would be pressed and released
      (STSLib's are not toggle gadgets, so that unselects them), and
      STSLib, which finds the group's new choice by the one still
      selected (HandleMXGadget()), would find none (MXChoice() -1). */
   if(ng->kind == SHIM_GK_RADIO &&
      (!gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(b)) ||
       (ng->g->Flags & SELECTED)))
      return;
   shim_input_activate(n->sw);
   shim_gadget_click(&n->sw->window, ng->g, 0);
   n->gadgets_dirty = 1;
   sync_gadgets(n);                     /* show the state it now has */
}

static void on_cycle(GtkComboBox *c, gpointer data)
{
   struct NGad *ng = data;
   struct NWin *n = ng->nw;
   struct { int current, ntext; char **text; } *cy = ng->g->UserData;
   int want = gtk_combo_box_get_active(c), i, clicks;
   if(n->syncing || want < 0 || !cy || cy->ntext <= 0) return;
   shim_input_activate(n->sw);
   /* each click moves it on by one (STSLib's HandleCycleGadget) */
   clicks = (want - cy->current + cy->ntext) % cy->ntext;
   for(i = 0; i < clicks; i++) shim_gadget_click(&n->sw->window, ng->g, 0);
}

static void on_entry_changed(GtkEditable *e, gpointer data)
{
   struct NGad *ng = data;
   char *t;
   if(ng->nw->syncing) return;
   t = latin1(gtk_entry_get_text(GTK_ENTRY(e)));
   shim_gadget_string_set(ng->g, t);
   g_free(t);
}

static void on_entry_activate(GtkEntry *e, gpointer data)
{
   struct NGad *ng = data;
   (void)e;
   if(ng->nw->syncing) return;
   shim_input_activate(ng->nw->sw);
   shim_gadget_string_done(&ng->nw->sw->window, ng->g);
}

/* LONGINT gadgets take digits and a sign only */
static void on_entry_insert(GtkEditable *e, gchar *text, gint len,
                            gpointer pos, gpointer data)
{
   gint i;
   (void)pos; (void)data;
   if(len < 0) len = (gint)strlen(text);
   for(i = 0; i < len; i++)
      if(!isdigit((unsigned char)text[i]) && text[i] != '-' && text[i] != '+')
      {
         g_signal_stop_emission_by_name(e, "insert-text");
         return;
      }
}

static UWORD scale_pot(GtkRange *r)
{
   double v = gtk_range_get_value(r);
   return((UWORD)(v < 0 ? 0 : v > MAXPOT ? MAXPOT : v + 0.5));
}

static void on_scale_changed(GtkRange *r, gpointer data)
{
   struct NGad *ng = data;
   if(ng->nw->syncing) return;
   shim_gadget_prop_set(&ng->nw->sw->window, ng->g, scale_pot(r),
                        ng->pressed ? 1 : 3);
}

static gboolean on_scale_button(GtkWidget *wd, GdkEventButton *e,
                                gpointer data)
{
   struct NGad *ng = data;
   if(ng->nw->syncing) return(FALSE);
   if(e->type == GDK_BUTTON_PRESS)
   {
      shim_input_activate(ng->nw->sw);
      ng->pressed = 1;
      shim_gadget_prop_set(&ng->nw->sw->window, ng->g,
                           scale_pot(GTK_RANGE(wd)), 0);
   }
   else if(e->type == GDK_BUTTON_RELEASE && ng->pressed)
   {
      ng->pressed = 0;
      shim_gadget_prop_set(&ng->nw->sw->window, ng->g,
                           scale_pot(GTK_RANGE(wd)), 2);
   }
   return(FALSE);
}

static void style(GtkWidget *wd)
{
   gtk_style_context_add_class(gtk_widget_get_style_context(wd), "amiga");
}

static char *gadget_text(struct Gadget *g)
{
   struct IntuiText *t;
   for(t = g->GadgetText; t && !t->IText; t = t->NextText) ;
   return(utf8(t ? g_strstrip(g_strdup((const char *)t->IText)) : ""));
}

static GtkWidget *new_widget(struct NGad *ng)
{
   struct Gadget *g = ng->g;
   GtkWidget *wd = NULL;
   char *t;
   switch(ng->kind)
   {
   case SHIM_GK_BUTTON:
      t = gadget_text(g);
      wd = (g->Activation & TOGGLESELECT) ? gtk_toggle_button_new_with_label(t)
                                          : gtk_button_new_with_label(t);
      g_free(t);
      gtk_widget_set_focus_on_click(wd, FALSE);
      g_signal_connect(wd, "clicked", G_CALLBACK(on_click), ng);
      break;
   case SHIM_GK_CHECK:
      wd = gtk_check_button_new();
      gtk_widget_set_focus_on_click(wd, FALSE);
      g_signal_connect(wd, "clicked", G_CALLBACK(on_click), ng);
      break;
   case SHIM_GK_RADIO:
   {
      /* one GTK group for each STSLib group (they share UserData) */
      struct NGad *o;
      for(o = ng->nw->gads; o; o = o->next)
         if(o->kind == SHIM_GK_RADIO && o->w && o->g->UserData == g->UserData)
            break;
      wd = o ? gtk_radio_button_new_from_widget(GTK_RADIO_BUTTON(o->w))
             : gtk_radio_button_new(NULL);
   }
      gtk_widget_set_focus_on_click(wd, FALSE);
      g_signal_connect(wd, "clicked", G_CALLBACK(on_click), ng);
      break;
   case SHIM_GK_CYCLE:
   {
      struct { int current, ntext; char **text; } *cy = g->UserData;
      int i;
      wd = gtk_combo_box_text_new();
      for(i = 0; i < cy->ntext; i++)
      {
         t = utf8(cy->text[i] ? g_strstrip(g_strdup(cy->text[i])) : "");
         gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(wd), t);
         g_free(t);
      }
      ng->ncycle = cy->ntext;
      gtk_widget_set_focus_on_click(wd, FALSE);
      g_signal_connect(wd, "changed", G_CALLBACK(on_cycle), ng);
      break;
   }
   case SHIM_GK_STRING:
   {
      struct StringInfo *si = g->SpecialInfo;
      wd = gtk_entry_new();
      if(si->MaxChars > 1) gtk_entry_set_max_length(GTK_ENTRY(wd),
                                                    si->MaxChars - 1);
      gtk_entry_set_width_chars(GTK_ENTRY(wd), 1);
      if(g->Activation & LONGINT)
      {
         gtk_entry_set_input_purpose(GTK_ENTRY(wd), GTK_INPUT_PURPOSE_NUMBER);
         g_signal_connect(wd, "insert-text", G_CALLBACK(on_entry_insert), ng);
      }
      g_signal_connect(wd, "changed", G_CALLBACK(on_entry_changed), ng);
      g_signal_connect(wd, "activate", G_CALLBACK(on_entry_activate), ng);
      break;
   }
   case SHIM_GK_PROP:
   {
      struct PropInfo *pi = g->SpecialInfo;
      BOOL vert = !(pi->Flags & FREEHORIZ);
      UWORD body = vert ? pi->VertBody : pi->HorizBody;
      wd = gtk_scale_new_with_range(vert ? GTK_ORIENTATION_VERTICAL
                                         : GTK_ORIENTATION_HORIZONTAL,
                                    0, MAXPOT, body ? body : MAXPOT / 16);
      gtk_scale_set_draw_value(GTK_SCALE(wd), FALSE);
      if(vert) gtk_range_set_inverted(GTK_RANGE(wd), FALSE);
      g_signal_connect(wd, "value-changed", G_CALLBACK(on_scale_changed), ng);
      g_signal_connect(wd, "button-press-event", G_CALLBACK(on_scale_button),
                       ng);
      g_signal_connect(wd, "button-release-event",
                       G_CALLBACK(on_scale_button), ng);
      break;
   }
   default:
      break;
   }
   if(wd) style(wd);
   return(wd);
}

/* Host position of Amiga window coordinates */
static int hx(struct NWin *n, int x)
{
   return((x - n->sw->window.BorderLeft) * n->sx);
}

static int hy(struct NWin *n, int y)
{
   return((y - n->sw->window.BorderTop) * n->sy);
}

/* How a text sits against the widgets beside it: 1 right-aligned (it
 * ends just before one: "XMin [    ]"), -1 left-aligned (it starts just
 * after one: "[x] Clip"), 0 centred. Amiga window coordinates. */
static int alignment(struct NWin *n, int x0, int y0, int x1, int y1)
{
   struct NGad *o;
   for(o = n->gads; o; o = o->next)
   {
      if(!o->w || o->y > y1 || o->y + o->ht <= y0) continue;
      if(o->x >= x1 - 2 && o->x <= x1 + 14) return(1);
      if(o->x + o->wd <= x0 + 2 && o->x + o->wd >= x0 - 14) return(-1);
   }
   return(0);
}

/* The texts of a gadget that is not a button, as labels where the
 * Amiga draws them */
static void place_labels(struct NGad *ng)
{
   struct NWin *n = ng->nw;
   struct IntuiText *t;
   int i = 0, gx, gy, gw, gh;

   if(ng->kind == SHIM_GK_BUTTON || ng->kind == SHIM_GK_CYCLE) return;
   shim_gadget_box(&n->sw->window, NULL, ng->g, &gx, &gy, &gw, &gh);
   for(t = ng->g->GadgetText; t && i < 64; t = t->NextText)
   {
      char *s;
      int   len, aw, ah, lw, lh, x, y, ax, ay;
      if(!t->IText || !*t->IText) continue;
      s = utf8((const char *)t->IText);
      if(i >= ng->nlabel)
      {
         ng->label[i] = gtk_label_new(s);
         style(ng->label[i]);
         gtk_fixed_put(GTK_FIXED(n->fixed), ng->label[i], 0, 0);
         gtk_widget_show(ng->label[i]);
         ng->nlabel = i + 1;
      }
      else if(strcmp(gtk_label_get_text(GTK_LABEL(ng->label[i])), s))
         gtk_label_set_text(GTK_LABEL(ng->label[i]), s);
      g_free(s);
      len = (int)strlen((const char *)t->IText);
      aw  = len * (t->ITextFont ? 8 : 8);
      ah  = t->ITextFont && t->ITextFont->ta_YSize ? t->ITextFont->ta_YSize
                                                   : 8;
      gtk_widget_get_preferred_width(ng->label[i], NULL, &lw);
      gtk_widget_get_preferred_height(ng->label[i], NULL, &lh);
      ax = gx + t->LeftEdge;
      ay = gy + t->TopEdge;
      switch(alignment(n, ax, ay, ax + aw, ay + ah))
      {
      case 1:  x = hx(n, ax + aw) - lw; break;
      case -1: x = hx(n, ax); break;
      default: x = hx(n, ax) + (aw * n->sx - lw) / 2; break;
      }
      y = hy(n, ay) + (ah * n->sy - lh) / 2;
      gtk_fixed_move(GTK_FIXED(n->fixed), ng->label[i], x, y);
      gtk_widget_set_sensitive(ng->label[i],
                               !(ng->g->Flags & GADGDISABLED));
      i++;
   }
   while(ng->nlabel > i) gtk_widget_destroy(ng->label[--ng->nlabel]);
}

/* A label gadget's borders (STSLib's BuildFrame(): a light and a dark
 * Border for each box) as GTK frames, one for each box. A box round a
 * single widget (STSLib puts one round its sliders) is left out: the
 * widget has its own. */
static void place_frames(struct NGad *ng)
{
   struct NWin   *n = ng->nw;
   struct Border *b;
   int  box[16][4], nb = 0, i, j, gx, gy, gw, gh;

   if(ng->kind != SHIM_GK_LABEL) return;
   shim_gadget_box(&n->sw->window, NULL, ng->g, &gx, &gy, &gw, &gh);
   if(!(ng->g->Flags & GADGIMAGE))
      for(b = ng->g->GadgetRender; b && nb < 16; b = b->NextBorder)
      {
         int x0 = 32767, y0 = 32767, x1 = -32768, y1 = -32768, k;
         if(!b->XY || b->Count < 2) continue;
         for(k = 0; k < b->Count; k++)
         {
            int x = gx + b->LeftEdge + b->XY[2 * k];
            int y = gy + b->TopEdge + b->XY[2 * k + 1];
            if(x < x0) x0 = x;
            if(x > x1) x1 = x;
            if(y < y0) y0 = y;
            if(y > y1) y1 = y;
         }
         /* the same box as one already seen (its other half)? */
         for(j = 0; j < nb; j++)
            if(abs(box[j][0] - x0) <= 3 && abs(box[j][1] - y0) <= 3 &&
               abs(box[j][2] - x1) <= 3 && abs(box[j][3] - y1) <= 3) break;
         if(j < nb)
         {
            if(x0 < box[j][0]) box[j][0] = x0;
            if(y0 < box[j][1]) box[j][1] = y0;
            if(x1 > box[j][2]) box[j][2] = x1;
            if(y1 > box[j][3]) box[j][3] = y1;
            continue;
         }
         box[nb][0] = x0; box[nb][1] = y0; box[nb][2] = x1; box[nb][3] = y1;
         nb++;
      }
   for(i = 0, j = 0; i < nb; i++)
   {
      struct NGad *o;
      int inside = 0, x0 = box[i][0], y0 = box[i][1];
      int x1 = box[i][2], y1 = box[i][3];
      if(x1 - x0 < 4 || y1 - y0 < 4) continue;          /* a line */
      for(o = n->gads; o; o = o->next)
         if(o->w && o->x >= x0 && o->y >= y0 && o->x + o->wd <= x1 + 1 &&
            o->y + o->ht <= y1 + 1)
            inside++;
      if(inside == 1)
      {
         for(o = n->gads; o; o = o->next)
            if(o->w && o->x >= x0 && o->y >= y0 && o->x + o->wd <= x1 + 1 &&
               o->y + o->ht <= y1 + 1)
               break;
         if(o->x - x0 <= 6 && o->y - y0 <= 6 && x1 - (o->x + o->wd) <= 6 &&
            y1 - (o->y + o->ht) <= 6)
            continue;                                 /* a widget's own */
      }
      if(j >= ng->nframe)
      {
         ng->frame[j] = gtk_frame_new(NULL);
         gtk_frame_set_shadow_type(GTK_FRAME(ng->frame[j]),
                                   GTK_SHADOW_ETCHED_IN);
         gtk_fixed_put(GTK_FIXED(n->fixed), ng->frame[j], 0, 0);
         gtk_widget_show(ng->frame[j]);
         ng->nframe = j + 1;
      }
      gtk_widget_set_size_request(ng->frame[j], (x1 - x0 + 1) * n->sx,
                                  (y1 - y0 + 1) * n->sy);
      gtk_fixed_move(GTK_FIXED(n->fixed), ng->frame[j], hx(n, x0), hy(n, y0));
      j++;
   }
   while(ng->nframe > j) gtk_widget_destroy(ng->frame[--ng->nframe]);
}

/* A widget as the gadget is now */
static void update_gad(struct NGad *ng)
{
   struct NWin   *n = ng->nw;
   struct Gadget *g = ng->g;
   int gx, gy, gw, gh;
   BOOL sel = (g->Flags & SELECTED) != 0;

   if(!ng->w) return;
   shim_gadget_box(&n->sw->window, NULL, g, &gx, &gy, &gw, &gh);
   if(gx != ng->x || gy != ng->y || gw != ng->wd || gh != ng->ht)
   {
      ng->x = gx; ng->y = gy; ng->wd = gw; ng->ht = gh;
      if(ng->kind == SHIM_GK_CHECK || ng->kind == SHIM_GK_RADIO)
      {
         /* the indicator, centred where the Amiga box is */
         int mw, mh;
         gtk_widget_get_preferred_width(ng->w, NULL, &mw);
         gtk_widget_get_preferred_height(ng->w, NULL, &mh);
         gtk_widget_set_size_request(ng->w, -1, -1);
         gtk_fixed_move(GTK_FIXED(n->fixed), ng->w,
                        hx(n, gx) + (gw * n->sx - mw) / 2,
                        hy(n, gy) + (gh * n->sy - mh) / 2);
      }
      else
      {
         gtk_widget_set_size_request(ng->w, gw * n->sx, gh * n->sy);
         gtk_fixed_move(GTK_FIXED(n->fixed), ng->w, hx(n, gx), hy(n, gy));
      }
   }
   gtk_widget_set_sensitive(ng->w, !(g->Flags & GADGDISABLED));
   switch(ng->kind)
   {
   case SHIM_GK_BUTTON:
   {
      char *t = gadget_text(g);
      if(strcmp(gtk_button_get_label(GTK_BUTTON(ng->w)) ?
                gtk_button_get_label(GTK_BUTTON(ng->w)) : "", t))
         gtk_button_set_label(GTK_BUTTON(ng->w), t);
      g_free(t);
      if(GTK_IS_TOGGLE_BUTTON(ng->w))
         gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(ng->w), sel);
      break;
   }
   case SHIM_GK_CHECK:
   case SHIM_GK_RADIO:
      gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(ng->w), sel);
      break;
   case SHIM_GK_CYCLE:
   {
      struct { int current, ntext; char **text; } *cy = g->UserData;
      if(cy && cy->current >= 0 && cy->current < ng->ncycle &&
         gtk_combo_box_get_active(GTK_COMBO_BOX(ng->w)) != cy->current)
         gtk_combo_box_set_active(GTK_COMBO_BOX(ng->w), cy->current);
      break;
   }
   case SHIM_GK_STRING:
   {
      struct StringInfo *si = g->SpecialInfo;
      char *t = utf8(si->Buffer ? (const char *)si->Buffer : "");
      if(strcmp(gtk_entry_get_text(GTK_ENTRY(ng->w)), t))
         gtk_entry_set_text(GTK_ENTRY(ng->w), t);
      g_free(t);
      break;
   }
   case SHIM_GK_PROP:
   {
      struct PropInfo *pi = g->SpecialInfo;
      UWORD pot = (pi->Flags & FREEHORIZ) ? pi->HorizPot : pi->VertPot;
      if(!ng->pressed && scale_pot(GTK_RANGE(ng->w)) != pot)
         gtk_range_set_value(GTK_RANGE(ng->w), pot);
      break;
   }
   default:
      break;
   }
}

static void sync_gadgets(struct NWin *n)
{
   struct Window *w = &n->sw->window;
   struct Gadget *g;
   struct NGad  **pp, *ng;
   int t;

   n->gadgets_dirty = 0;
   n->syncing = 1;
   for(ng = n->gads; ng; ng = ng->next) ng->seen = 0;
   for(g = w->FirstGadget; g; g = g->NextGadget)
   {
      int k = shim_gadget_kind(w, NULL, g);
      if(k == SHIM_GK_NONE) continue;
      ng = find_gad(n, g);
      if(ng && ng->kind != k)
      {
         for(pp = &n->gads; *pp; pp = &(*pp)->next)
            if(*pp == ng) { *pp = ng->next; break; }
         free_gad(ng);
         ng = NULL;
      }
      if(!ng)
      {
         if(!(ng = calloc(1, sizeof(*ng)))) continue;
         ng->nw = n; ng->g = g; ng->kind = k;
         ng->x = ng->y = -10000;
         if((ng->w = new_widget(ng)) != NULL)
         {
            gtk_fixed_put(GTK_FIXED(n->fixed), ng->w, 0, 0);
            gtk_widget_show(ng->w);
         }
         ng->next = n->gads;
         n->gads = ng;
      }
      ng->seen = 1;
      update_gad(ng);
   }
   for(pp = &n->gads; *pp; )
   {
      ng = *pp;
      if(ng->seen) { pp = &ng->next; continue; }
      *pp = ng->next;
      free_gad(ng);
   }
   /* texts and frames last: they are placed against the widgets */
   for(ng = n->gads; ng; ng = ng->next)
   {
      place_labels(ng);
      place_frames(ng);
   }
   n->syncing = 0;
   t = all_native(n);
   if(t != n->transparent)
   {
      n->transparent = t;
      shim_gfx_dirty = 1;
   }
}

void shim_native_gadget(struct Window *w, struct Gadget *g)
{
   struct NWin *n = nwin_of(w);
   (void)g;
   if(n) n->gadgets_dirty = 1;
}

BOOL shim_native_activate_string(struct Window *w, struct Gadget *g)
{
   struct NWin *n = nwin_of(w);
   struct NGad *ng;
   if(!n) return(FALSE);
   if(n->gadgets_dirty) sync_gadgets(n);
   if(!(ng = find_gad(n, g)) || !ng->w) return(FALSE);
   gtk_widget_grab_focus(ng->w);
   gtk_editable_select_region(GTK_EDITABLE(ng->w), 0, 0);
   gtk_editable_set_position(GTK_EDITABLE(ng->w), -1);
   return(TRUE);
}

/* ================================================================ */
/* The file requester                                                */
/* ================================================================ */
/* An AmigaDOS pattern (#? and ?) as a glob, appended to s */
static void append_glob(GString *s, const char *pat, const char *end)
{
   for(; pat < end; pat++)
   {
      if(pat[0] == '#' && pat[1] == '?') { g_string_append_c(s, '*'); pat++; }
      else if(pat[0] == '#' && pat[1])    { g_string_append_c(s, pat[1]);
                                            g_string_append_c(s, '*'); pat++; }
      else g_string_append_c(s, *pat);
   }
}

/* The globs an AmigaDOS pattern stands for, one for each of its
 * alternatives ("#?.(rx|lua)": "*.rx *.lua"), appended to names, for
 * the filter's name. done: the part already expanded. */
static void pattern_names(GString *names, GString *done, const char *pat)
{
   const char *open = strchr(pat, '('), *q, *alt, *end = NULL;
   int depth = 0;

   if(open)
      for(q = open; *q && !end; q++)
         if(*q == '(') depth++;
         else if(*q == ')' && --depth == 0) end = q;
   if(!end)
   {
      GString *g = g_string_new(done->str);
      append_glob(g, pat, pat + strlen(pat));
      if(names->len) g_string_append_c(names, ' ');
      g_string_append(names, g->str);
      g_string_free(g, TRUE);
      return;
   }
   depth = 0;
   for(alt = q = open + 1; q <= end; q++)
   {
      if(*q == '(') depth++;
      else if(*q == ')' && depth) depth--;
      else if(!depth && (*q == '|' || q == end))
      {
         GString *d = g_string_new(done->str), *rest = g_string_new(NULL);
         append_glob(d, pat, open);
         g_string_append_len(rest, alt, q - alt);
         g_string_append(rest, end + 1);
         pattern_names(names, d, rest->str);
         g_string_free(d, TRUE);
         g_string_free(rest, TRUE);
         alt = q + 1;
      }
   }
}

/* The filter: the file's name matches the AmigaDOS pattern, as the
 * Amiga's requester matched it (ignoring case) */
static gboolean pattern_filter(const GtkFileFilterInfo *info, gpointer pat)
{
   return(info->display_name &&
          shim_pattern_match((const char *)pat, info->display_name));
}

BOOL shim_native_file_request(struct Window *parent, const char *title,
                              const char *oktext, BOOL save, BOOL drawers,
                              char *dir, size_t dirsize, char *file,
                              size_t filesize, const char *pattern, BOOL *ok)
{
   struct NWin *pn = parent ? nwin_of(parent) : root;
   GtkWidget *dlg;
   GtkFileChooser *fc;
   char *t, *okt, real[PATH_MAX];
   gint  r;

   *ok = FALSE;
   if(!gtk_up) return(FALSE);
   if(!pn) pn = root;
   t = utf8(title);
   okt = oktext ? utf8(oktext) : g_strdup(save ? "_Save" : "_Open");
   dlg = gtk_file_chooser_dialog_new(t, pn ? GTK_WINDOW(pn->top) : NULL,
                                     drawers ? GTK_FILE_CHOOSER_ACTION_SELECT_FOLDER
                                     : save ? GTK_FILE_CHOOSER_ACTION_SAVE
                                            : GTK_FILE_CHOOSER_ACTION_OPEN,
                                     "_Cancel", GTK_RESPONSE_CANCEL,
                                     okt, GTK_RESPONSE_ACCEPT, NULL);
   g_free(t);
   g_free(okt);
   fc = GTK_FILE_CHOOSER(dlg);
   gtk_window_set_modal(GTK_WINDOW(dlg), TRUE);
   gtk_dialog_set_default_response(GTK_DIALOG(dlg), GTK_RESPONSE_ACCEPT);
   gtk_file_chooser_set_local_only(fc, TRUE);
   /* as desktop programs do; the Amiga's asked nothing */
   if(save) gtk_file_chooser_set_do_overwrite_confirmation(fc, TRUE);
   if(realpath(*dir ? dir : ".", real))
      gtk_file_chooser_set_current_folder(fc, real);
   if(save && *file)
   {
      char *u = utf8(file);
      gtk_file_chooser_set_current_name(fc, u);
      g_free(u);
   }
   else if(*file && realpath(*dir ? dir : ".", real))
   {
      char *path = g_build_filename(real, file, NULL);
      gtk_file_chooser_select_filename(fc, path);
      g_free(path);
   }
   if(pattern && *pattern && strcmp(pattern, "#?") && strcmp(pattern, "*") &&
      !drawers)
   {
      GtkFileFilter *f = gtk_file_filter_new(), *all = gtk_file_filter_new();
      GString *names = g_string_new(NULL), *none = g_string_new(NULL);
      char *u;
      pattern_names(names, none, pattern);
      u = utf8(names->str);
      gtk_file_filter_add_custom(f, GTK_FILE_FILTER_DISPLAY_NAME,
                                 pattern_filter, g_strdup(pattern), g_free);
      gtk_file_filter_set_name(f, u);
      gtk_file_filter_add_pattern(all, "*");
      gtk_file_filter_set_name(all, "All files");
      gtk_file_chooser_add_filter(fc, f);
      gtk_file_chooser_add_filter(fc, all);
      g_string_free(names, TRUE);
      g_string_free(none, TRUE);
      g_free(u);
   }
   file_dialog = dlg;
   r = gtk_dialog_run(GTK_DIALOG(dlg));
   file_dialog = NULL;
   if(r == GTK_RESPONSE_ACCEPT || (r == SCRIPT_RESPONSE && file_answer))
   {
      char *path = r == SCRIPT_RESPONSE ? g_strdup(file_answer)
                               : gtk_file_chooser_get_filename(fc);
      if(path)
      {
         if(drawers)
         {
            snprintf(dir, dirsize, "%s", path);
            if(filesize) file[0] = 0;
         }
         else
         {
            char *d = g_path_get_dirname(path), *b = g_path_get_basename(path);
            snprintf(dir, dirsize, "%s", d);
            snprintf(file, filesize, "%s", b);
            g_free(d);
            g_free(b);
         }
         g_free(path);
         *ok = TRUE;
      }
   }
   g_free(file_answer);
   file_answer = NULL;
   gtk_widget_destroy(dlg);
   while(gtk_events_pending()) gtk_main_iteration_do(FALSE);
   return(TRUE);
}

/* ================================================================ */
/* AutoRequest()                                                     */
/* ================================================================ */
/* Button texts: Amiga ones are often padded ("  OK  ") and in capitals
 * ("CANCEL"): shown as "Cancel", as desktop buttons are (but "OK") */
static char *button_text(const char *s)
{
   char *t = g_strstrip(g_strdup(s)), *u, *p;
   BOOL caps = strlen(t) > 2;
   for(p = t; *p; p++)
      if(islower((unsigned char)*p)) caps = FALSE;
   if(caps)
      for(p = t + 1; *p; p++)
         *p = (char)(isalpha((unsigned char)p[-1]) ? tolower((unsigned char)*p)
                                                   : *p);
   u = utf8(t);
   g_free(t);
   return(u);
}

BOOL shim_native_auto_request(struct Window *w, const char *body,
                              const char *pos, const char *neg, BOOL *result)
{
   struct NWin *pn = w ? nwin_of(w) : NULL;
   struct ShimWindow *was = shim_active_window();
   GtkWidget *dlg, *content, *label;
   char *t;
   gint  r;

   *result = FALSE;
   if(!gtk_up) return(FALSE);
   if(!pn) pn = root;
   dlg = gtk_dialog_new();
   /* titled with the first word of the window's title ("AMPlot2") */
   t = g_strdup(pn && gtk_window_get_title(GTK_WINDOW(pn->top))
                ? gtk_window_get_title(GTK_WINDOW(pn->top)) : "");
   t[strcspn(t, " ")] = 0;
   gtk_window_set_title(GTK_WINDOW(dlg), t);
   g_free(t);
   if(pn) gtk_window_set_transient_for(GTK_WINDOW(dlg), GTK_WINDOW(pn->top));
   gtk_window_set_modal(GTK_WINDOW(dlg), TRUE);
   gtk_window_set_resizable(GTK_WINDOW(dlg), FALSE);
   gtk_window_set_position(GTK_WINDOW(dlg), GTK_WIN_POS_CENTER_ON_PARENT);
   content = gtk_dialog_get_content_area(GTK_DIALOG(dlg));
   gtk_container_set_border_width(GTK_CONTAINER(content), 12);
   t = utf8(body);
   label = gtk_label_new(t);
   g_free(t);
   gtk_label_set_justify(GTK_LABEL(label), GTK_JUSTIFY_CENTER);
   gtk_widget_set_margin_bottom(label, 12);
   gtk_box_pack_start(GTK_BOX(content), label, TRUE, TRUE, 0);
   /* one button when both say the same (STSLib: OK, OK) */
   if(pos && neg)
   {
      char *a = g_strstrip(g_strdup(pos)), *b = g_strstrip(g_strdup(neg));
      if(!g_ascii_strcasecmp(a, b)) neg = NULL;
      g_free(a);
      g_free(b);
   }
   if(neg)
   {
      t = button_text(neg);
      gtk_dialog_add_button(GTK_DIALOG(dlg), t, GTK_RESPONSE_NO);
      g_free(t);
   }
   t = button_text(pos ? pos : "OK");
   gtk_dialog_add_button(GTK_DIALOG(dlg), t, GTK_RESPONSE_YES);
   g_free(t);
   gtk_dialog_set_default_response(GTK_DIALOG(dlg), GTK_RESPONSE_YES);
   gtk_widget_show_all(dlg);
   msg_dialog = dlg;
   r = gtk_dialog_run(GTK_DIALOG(dlg));
   msg_dialog = NULL;
   gtk_widget_destroy(dlg);
   /* Esc or the close button: the negative choice, if there is one */
   *result = r == GTK_RESPONSE_YES || (r != GTK_RESPONSE_NO && !neg);
   if(was && was->native) gtk_window_present(GTK_WINDOW(
                                            ((struct NWin *)was->native)->top));
   while(gtk_events_pending()) gtk_main_iteration_do(FALSE);
   return(TRUE);
}

/* ================================================================ */
/* Palette (HostPaletteRequest(): amiga_host.h)                      */
/* ================================================================ */
/* The screen's colours first..first+count-1 as swatches (none for one
 * colour); the chosen one's colour, any of 2^24, in GTK's colour editor
 * and as red, green and blue of 0 to 255. Changes are made to the
 * screen as they are made (so the windows show them); Cancel puts the
 * colours back. */
struct PalDlg {
   struct ShimScreen *s;
   int        first, count, sel, syncing;
   GtkWidget *swatch[256];
   GtkWidget *chooser, *spin[3];
};
static struct PalDlg *pal_cur = NULL;

static gboolean pal_draw_swatch(GtkWidget *wd, cairo_t *cr, gpointer data)
{
   struct PalDlg *p = pal_cur;
   int   i = GPOINTER_TO_INT(data);
   ULONG c;
   if(!p) return(FALSE);
   c = shim_cm_rgb24(&p->s->colormap, i);
   cairo_set_source_rgb(cr, ((c >> 16) & 0xFF) / 255.0,
                        ((c >> 8) & 0xFF) / 255.0, (c & 0xFF) / 255.0);
   cairo_rectangle(cr, 0, 0, gtk_widget_get_allocated_width(wd),
                   gtk_widget_get_allocated_height(wd));
   cairo_fill_preserve(cr);
   cairo_set_source_rgb(cr, 0.3, 0.3, 0.3);
   cairo_set_line_width(cr, 1.0);
   cairo_stroke(cr);
   return(FALSE);
}

/* Show the chosen colour in the editor and the numbers */
static void pal_show(struct PalDlg *p)
{
   ULONG   c = shim_cm_rgb24(&p->s->colormap, p->sel);
   GdkRGBA rgba;
   p->syncing++;
   gtk_spin_button_set_value(GTK_SPIN_BUTTON(p->spin[0]), (c >> 16) & 0xFF);
   gtk_spin_button_set_value(GTK_SPIN_BUTTON(p->spin[1]), (c >> 8) & 0xFF);
   gtk_spin_button_set_value(GTK_SPIN_BUTTON(p->spin[2]), c & 0xFF);
   rgba.red   = ((c >> 16) & 0xFF) / 255.0;
   rgba.green = ((c >> 8) & 0xFF) / 255.0;
   rgba.blue  = (c & 0xFF) / 255.0;
   rgba.alpha = 1.0;
   gtk_color_chooser_set_rgba(GTK_COLOR_CHOOSER(p->chooser), &rgba);
   p->syncing--;
}

/* Make the chosen colour r, g, b (0 to 255) */
static void pal_set(struct PalDlg *p, int r, int g, int b)
{
   SetRGB32(&p->s->screen.ViewPort, (ULONG)p->sel, (ULONG)r * 0x01010101u,
            (ULONG)g * 0x01010101u, (ULONG)b * 0x01010101u);
   gtk_widget_queue_draw(p->swatch[p->sel - p->first]);
   present_all();
}

static void pal_select(struct PalDlg *p, int i)
{
   int k;
   if(i < p->first || i >= p->first + p->count) return;
   p->sel = i;
   p->syncing++;
   for(k = 0; k < p->count; k++)
      gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(p->swatch[k]),
                                   k == i - p->first);
   p->syncing--;
   pal_show(p);
}

static void pal_on_swatch(GtkToggleButton *b, gpointer data)
{
   struct PalDlg *p = pal_cur;
   if(!p || p->syncing) return;
   (void)b;
   pal_select(p, GPOINTER_TO_INT(data));
}

static void pal_on_spin(GtkSpinButton *sb, gpointer data)
{
   struct PalDlg *p = pal_cur;
   (void)sb; (void)data;
   if(!p || p->syncing) return;
   pal_set(p, gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(p->spin[0])),
           gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(p->spin[1])),
           gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(p->spin[2])));
   pal_show(p);
}

static void pal_on_chooser(GObject *o, GParamSpec *ps, gpointer data)
{
   struct PalDlg *p = pal_cur;
   GdkRGBA rgba;
   (void)ps; (void)data;
   if(!p || p->syncing) return;
   gtk_color_chooser_get_rgba(GTK_COLOR_CHOOSER(o), &rgba);
   pal_set(p, (int)(rgba.red * 255.0 + 0.5), (int)(rgba.green * 255.0 + 0.5),
           (int)(rgba.blue * 255.0 + 0.5));
   p->syncing++;
   gtk_spin_button_set_value(GTK_SPIN_BUTTON(p->spin[0]),
                             (int)(rgba.red * 255.0 + 0.5));
   gtk_spin_button_set_value(GTK_SPIN_BUTTON(p->spin[1]),
                             (int)(rgba.green * 255.0 + 0.5));
   gtk_spin_button_set_value(GTK_SPIN_BUTTON(p->spin[2]),
                             (int)(rgba.blue * 255.0 + 0.5));
   p->syncing--;
}

BOOL shim_native_palette_request(struct Window *w, const char *title,
                                 int first, int count, int current,
                                 int *result)
{
   struct NWin *pn = w ? nwin_of(w) : NULL;
   struct ShimWindow *was = shim_active_window();
   struct ShimScreen *s;
   struct PalDlg p;
   ULONG  saved[256];
   GtkWidget *dlg, *content, *grid, *hbox, *lab;
   static const char *names[3] = { "Red", "Green", "Blue" };
   char  *t;
   gint   r;
   int    i;

   *result = -1;
   if(!gtk_up) return(FALSE);
   if(!pn) pn = root;
   if(!pn || !(s = screen_of(pn->sw))) return(FALSE);
   if(first < 0) first = 0;
   if(count > s->colormap.Count - first) count = s->colormap.Count - first;
   if(count > 256) count = 256;
   if(count < 1) return(FALSE);
   if(current < first || current >= first + count) current = first;

   memset(&p, 0, sizeof(p));
   p.s     = s;
   p.first = first;
   p.count = count;
   p.sel   = current;
   for(i = 0; i < count; i++) saved[i] = shim_cm_rgb24(&s->colormap, first + i);

   dlg = gtk_dialog_new();
   t = utf8(title ? title : "Palette");
   gtk_window_set_title(GTK_WINDOW(dlg), t);
   g_free(t);
   if(pn) gtk_window_set_transient_for(GTK_WINDOW(dlg), GTK_WINDOW(pn->top));
   gtk_window_set_modal(GTK_WINDOW(dlg), TRUE);
   gtk_window_set_resizable(GTK_WINDOW(dlg), FALSE);
   gtk_window_set_position(GTK_WINDOW(dlg), GTK_WIN_POS_CENTER_ON_PARENT);
   content = gtk_dialog_get_content_area(GTK_DIALOG(dlg));
   gtk_container_set_border_width(GTK_CONTAINER(content), 12);
   gtk_box_set_spacing(GTK_BOX(content), 10);

   /* the colours, eight to a row, each with its number */
   grid = gtk_grid_new();
   gtk_grid_set_row_spacing(GTK_GRID(grid), 4);
   gtk_grid_set_column_spacing(GTK_GRID(grid), 4);
   gtk_widget_set_halign(grid, GTK_ALIGN_CENTER);
   for(i = 0; i < count; i++)
   {
      GtkWidget *b = gtk_toggle_button_new(), *box, *da;
      char num[8];
      box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 2);
      da  = gtk_drawing_area_new();
      gtk_widget_set_size_request(da, 32, 24);
      g_signal_connect(da, "draw", G_CALLBACK(pal_draw_swatch),
                       GINT_TO_POINTER(first + i));
      snprintf(num, sizeof(num), "%d", first + i);
      gtk_box_pack_start(GTK_BOX(box), da, FALSE, FALSE, 0);
      gtk_box_pack_start(GTK_BOX(box), gtk_label_new(num), FALSE, FALSE, 0);
      gtk_container_add(GTK_CONTAINER(b), box);
      gtk_widget_set_focus_on_click(b, FALSE);
      g_signal_connect(b, "toggled", G_CALLBACK(pal_on_swatch),
                       GINT_TO_POINTER(first + i));
      gtk_grid_attach(GTK_GRID(grid), b, i % 8, i / 8, 1, 1);
      p.swatch[i] = b;
   }
   gtk_box_pack_start(GTK_BOX(content), grid, FALSE, FALSE, 0);
   gtk_widget_set_no_show_all(grid, count == 1);

   /* its colour */
   p.chooser = gtk_color_chooser_widget_new();
   gtk_color_chooser_set_use_alpha(GTK_COLOR_CHOOSER(p.chooser), FALSE);
   g_object_set(p.chooser, "show-editor", TRUE, NULL);
   g_signal_connect(p.chooser, "notify::rgba", G_CALLBACK(pal_on_chooser),
                    NULL);
   gtk_box_pack_start(GTK_BOX(content), p.chooser, FALSE, FALSE, 0);

   hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
   gtk_widget_set_halign(hbox, GTK_ALIGN_CENTER);
   for(i = 0; i < 3; i++)
   {
      lab = gtk_label_new(names[i]);
      gtk_widget_set_margin_start(lab, i ? 12 : 0);
      gtk_box_pack_start(GTK_BOX(hbox), lab, FALSE, FALSE, 0);
      p.spin[i] = gtk_spin_button_new_with_range(0, 255, 1);
      gtk_spin_button_set_numeric(GTK_SPIN_BUTTON(p.spin[i]), TRUE);
      g_signal_connect(p.spin[i], "value-changed", G_CALLBACK(pal_on_spin),
                       NULL);
      gtk_box_pack_start(GTK_BOX(hbox), p.spin[i], FALSE, FALSE, 0);
   }
   gtk_box_pack_start(GTK_BOX(content), hbox, FALSE, FALSE, 0);

   gtk_dialog_add_button(GTK_DIALOG(dlg), "_Cancel", GTK_RESPONSE_CANCEL);
   gtk_dialog_add_button(GTK_DIALOG(dlg), "_OK", GTK_RESPONSE_OK);
   gtk_dialog_set_default_response(GTK_DIALOG(dlg), GTK_RESPONSE_OK);

   pal_cur = &p;
   pal_select(&p, current);
   gtk_widget_show_all(dlg);
   pal_dialog = dlg;
   r = gtk_dialog_run(GTK_DIALOG(dlg));
   pal_dialog = NULL;
   pal_cur = NULL;
   gtk_widget_destroy(dlg);
   if(r == GTK_RESPONSE_OK)
      *result = p.sel;
   else
   {
      for(i = 0; i < count; i++)
         SetRGB32(&s->screen.ViewPort, (ULONG)(first + i),
                  ((saved[i] >> 16) & 0xFF) * 0x01010101u,
                  ((saved[i] >> 8) & 0xFF) * 0x01010101u,
                  (saved[i] & 0xFF) * 0x01010101u);
      present_all();
   }
   if(was && was->native) gtk_window_present(GTK_WINDOW(
                                            ((struct NWin *)was->native)->top));
   while(gtk_events_pending()) gtk_main_iteration_do(FALSE);
   return(TRUE);
}

/* ================================================================ */
/* Fonts (HostFontRequest(): amiga_host.h)                           */
/* ================================================================ */
/* The standard PostScript fonts (shim_psfonts) as a list of families,
 * the chosen family's styles and a size in points, with the text shown
 * in the font chosen at that size. A name that is not one of them (one
 * typed into a file) is kept until another is chosen. */
struct FontDlg {
   GtkListStore *fams, *stys, *sizes;
   GtkWidget    *famview, *styview, *sizeview, *spin, *preview, *name;
   int           fam, sty, syncing;
   char          other[256];             /* a name not in the list      */
   char         *sample;                 /* UTF-8                       */
};
static struct FontDlg *font_cur = NULL;
static const int font_sizes[] = { 6, 7, 8, 9, 10, 11, 12, 14, 16, 18, 20,
                                  24, 28, 32, 36, 48, 60, 72 };

static const char *font_psname(struct FontDlg *d)
{
   if(d->fam >= 0) return(shim_psfonts[d->fam].style[d->sty].psname);
   return(d->other);
}

static gboolean font_draw(GtkWidget *wd, cairo_t *cr, gpointer data)
{
   struct FontDlg *d = font_cur;
   double  size, h = gtk_widget_get_allocated_height(wd);
   cairo_text_extents_t te;
   cairo_font_extents_t fe;
   void   *match;
   (void)data;
   if(!d) return(FALSE);
   cairo_set_source_rgb(cr, 1, 1, 1);
   cairo_paint(cr);
   size = gtk_spin_button_get_value(GTK_SPIN_BUTTON(d->spin)) * 96.0 / 72.0;
   match = shim_psfont_match(font_psname(d));
#ifdef SHIM_HAVE_SYSTEM_FONTS
   if(match)
   {
      cairo_font_face_t *face =
         cairo_ft_font_face_create_for_pattern((FcPattern *)match);
      cairo_set_font_face(cr, face);
      cairo_font_face_destroy(face);
      FcPatternDestroy((FcPattern *)match);
   }
   else
#endif
      cairo_select_font_face(cr, font_psname(d), CAIRO_FONT_SLANT_NORMAL,
                             CAIRO_FONT_WEIGHT_NORMAL);
   (void)match;
   cairo_set_font_size(cr, size);
   cairo_font_extents(cr, &fe);
   cairo_text_extents(cr, d->sample, &te);
   cairo_set_source_rgb(cr, 0, 0, 0);
   cairo_move_to(cr, 10, (h - (fe.ascent + fe.descent)) / 2 + fe.ascent);
   cairo_show_text(cr, d->sample);
   return(FALSE);
}

/* Show the chosen font: its styles, its name, the preview */
static void font_show(struct FontDlg *d)
{
   GtkTreeIter it;
   GtkTreePath *path;
   int s;
   d->syncing++;
   gtk_list_store_clear(d->stys);
   if(d->fam >= 0)
   {
      for(s = 0; s < 4 && shim_psfonts[d->fam].style[s].psname; s++)
         gtk_list_store_insert_with_values(d->stys, &it, -1, 0,
                                    shim_psfonts[d->fam].style[s].label, -1);
      path = gtk_tree_path_new_from_indices(d->fam, -1);
      gtk_tree_selection_select_path(
         gtk_tree_view_get_selection(GTK_TREE_VIEW(d->famview)), path);
      gtk_tree_view_scroll_to_cell(GTK_TREE_VIEW(d->famview), path, NULL,
                                   FALSE, 0, 0);
      gtk_tree_path_free(path);
      path = gtk_tree_path_new_from_indices(d->sty, -1);
      gtk_tree_selection_select_path(
         gtk_tree_view_get_selection(GTK_TREE_VIEW(d->styview)), path);
      gtk_tree_path_free(path);
   }
   else
      gtk_tree_selection_unselect_all(
         gtk_tree_view_get_selection(GTK_TREE_VIEW(d->famview)));
   gtk_label_set_text(GTK_LABEL(d->name), font_psname(d));
   d->syncing--;
   gtk_widget_queue_draw(d->preview);
}

/* Choose a font by PostScript name, and a size if it is above 0 */
static void font_pick(struct FontDlg *d, const char *name, double size)
{
   int s = 0;
   const struct ShimPSFamily *f = shim_psfont_find(name, &s);
   if(f) { d->fam = (int)(f - shim_psfonts); d->sty = s; }
   else  { d->fam = -1; snprintf(d->other, sizeof(d->other), "%s", name); }
   if(size > 0.0) gtk_spin_button_set_value(GTK_SPIN_BUTTON(d->spin), size);
   font_show(d);
}

static void font_on_family(GtkTreeSelection *sel, gpointer data)
{
   struct FontDlg *d = font_cur;
   GtkTreeModel *m;
   GtkTreeIter   it;
   GtkTreePath  *path;
   (void)data;
   if(!d || d->syncing || !gtk_tree_selection_get_selected(sel, &m, &it))
      return;
   path = gtk_tree_model_get_path(m, &it);
   d->fam = gtk_tree_path_get_indices(path)[0];
   gtk_tree_path_free(path);
   d->sty = 0;
   font_show(d);
}

static void font_on_style(GtkTreeSelection *sel, gpointer data)
{
   struct FontDlg *d = font_cur;
   GtkTreeModel *m;
   GtkTreeIter   it;
   GtkTreePath  *path;
   (void)data;
   if(!d || d->syncing || d->fam < 0 ||
      !gtk_tree_selection_get_selected(sel, &m, &it))
      return;
   path = gtk_tree_model_get_path(m, &it);
   d->sty = gtk_tree_path_get_indices(path)[0];
   gtk_tree_path_free(path);
   gtk_label_set_text(GTK_LABEL(d->name), font_psname(d));
   gtk_widget_queue_draw(d->preview);
}

static void font_on_size_list(GtkTreeSelection *sel, gpointer data)
{
   struct FontDlg *d = font_cur;
   GtkTreeModel *m;
   GtkTreeIter   it;
   GtkTreePath  *path;
   (void)data;
   if(!d || d->syncing || !gtk_tree_selection_get_selected(sel, &m, &it))
      return;
   path = gtk_tree_model_get_path(m, &it);
   d->syncing++;
   gtk_spin_button_set_value(GTK_SPIN_BUTTON(d->spin),
                             font_sizes[gtk_tree_path_get_indices(path)[0]]);
   d->syncing--;
   gtk_tree_path_free(path);
   gtk_widget_queue_draw(d->preview);
}

static void font_on_spin(GtkSpinButton *sb, gpointer data)
{
   struct FontDlg *d = font_cur;
   double v = gtk_spin_button_get_value(sb);
   size_t i;
   (void)data;
   if(!d) return;
   /* the list follows, if the size is one of its */
   if(!d->syncing)
   {
      GtkTreeSelection *sel =
         gtk_tree_view_get_selection(GTK_TREE_VIEW(d->sizeview));
      d->syncing++;
      gtk_tree_selection_unselect_all(sel);
      for(i = 0; i < sizeof(font_sizes) / sizeof(font_sizes[0]); i++)
         if(v == font_sizes[i])
         {
            GtkTreePath *path = gtk_tree_path_new_from_indices((int)i, -1);
            gtk_tree_selection_select_path(sel, path);
            gtk_tree_view_scroll_to_cell(GTK_TREE_VIEW(d->sizeview), path,
                                         NULL, FALSE, 0, 0);
            gtk_tree_path_free(path);
         }
      d->syncing--;
   }
   gtk_widget_queue_draw(d->preview);
}

/* A list of one column of text, in a scrolled box w x h */
static GtkWidget *font_list(GtkListStore *store, const char *title,
                            GtkWidget **view, int w, int h)
{
   GtkWidget *sw = gtk_scrolled_window_new(NULL, NULL);
   GtkCellRenderer *r = gtk_cell_renderer_text_new();
   *view = gtk_tree_view_new_with_model(GTK_TREE_MODEL(store));
   gtk_tree_view_insert_column_with_attributes(GTK_TREE_VIEW(*view), -1,
                                               title, r, "text", 0, NULL);
   gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(sw), GTK_POLICY_NEVER,
                                  GTK_POLICY_AUTOMATIC);
   gtk_scrolled_window_set_shadow_type(GTK_SCROLLED_WINDOW(sw), GTK_SHADOW_IN);
   gtk_widget_set_size_request(sw, w, h);
   gtk_container_add(GTK_CONTAINER(sw), *view);
   return(sw);
}

BOOL shim_native_font_request(struct Window *w, const char *title,
                              char *name, int namelen, double *size,
                              const char *sample, int *result)
{
   struct NWin *pn = w ? nwin_of(w) : NULL;
   struct ShimWindow *was = shim_active_window();
   struct FontDlg d;
   GtkWidget *dlg, *content, *hbox, *vbox, *frame;
   GtkTreeIter it;
   char  *t, num[16];
   gint   r;
   size_t i;

   *result = 0;
   if(!gtk_up) return(FALSE);
   if(!pn) pn = root;

   memset(&d, 0, sizeof(d));
   d.fam    = -1;
   d.sample = utf8(sample && *sample ? sample : "AaBbCc 0123456789");
   d.fams   = gtk_list_store_new(1, G_TYPE_STRING);
   d.stys   = gtk_list_store_new(1, G_TYPE_STRING);
   d.sizes  = gtk_list_store_new(1, G_TYPE_STRING);
   for(i = 0; shim_psfonts[i].family; i++)
      gtk_list_store_insert_with_values(d.fams, &it, -1, 0,
                                        shim_psfonts[i].family, -1);
   for(i = 0; i < sizeof(font_sizes) / sizeof(font_sizes[0]); i++)
   {
      snprintf(num, sizeof(num), "%d", font_sizes[i]);
      gtk_list_store_insert_with_values(d.sizes, &it, -1, 0, num, -1);
   }

   dlg = gtk_dialog_new();
   t = utf8(title ? title : "Font");
   gtk_window_set_title(GTK_WINDOW(dlg), t);
   g_free(t);
   if(pn) gtk_window_set_transient_for(GTK_WINDOW(dlg), GTK_WINDOW(pn->top));
   gtk_window_set_modal(GTK_WINDOW(dlg), TRUE);
   gtk_window_set_position(GTK_WINDOW(dlg), GTK_WIN_POS_CENTER_ON_PARENT);
   content = gtk_dialog_get_content_area(GTK_DIALOG(dlg));
   gtk_container_set_border_width(GTK_CONTAINER(content), 12);
   gtk_box_set_spacing(GTK_BOX(content), 10);

   hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
   gtk_box_pack_start(GTK_BOX(hbox),
                      font_list(d.fams, "Family", &d.famview, 220, 260),
                      TRUE, TRUE, 0);
   gtk_box_pack_start(GTK_BOX(hbox),
                      font_list(d.stys, "Style", &d.styview, 140, 260),
                      FALSE, TRUE, 0);
   vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
   d.spin = gtk_spin_button_new_with_range(1, 500, 1);
   gtk_spin_button_set_digits(GTK_SPIN_BUTTON(d.spin), 1);
   gtk_box_pack_start(GTK_BOX(vbox), d.spin, FALSE, FALSE, 0);
   gtk_box_pack_start(GTK_BOX(vbox),
                      font_list(d.sizes, "Size (pt)", &d.sizeview, 80, 220),
                      TRUE, TRUE, 0);
   gtk_box_pack_start(GTK_BOX(hbox), vbox, FALSE, TRUE, 0);
   gtk_box_pack_start(GTK_BOX(content), hbox, TRUE, TRUE, 0);

   frame = gtk_frame_new(NULL);
   d.preview = gtk_drawing_area_new();
   gtk_widget_set_size_request(d.preview, -1, 90);
   g_signal_connect(d.preview, "draw", G_CALLBACK(font_draw), NULL);
   gtk_container_add(GTK_CONTAINER(frame), d.preview);
   gtk_box_pack_start(GTK_BOX(content), frame, FALSE, FALSE, 0);
   d.name = gtk_label_new("");
   gtk_label_set_selectable(GTK_LABEL(d.name), TRUE);
   gtk_widget_set_halign(d.name, GTK_ALIGN_START);
   gtk_box_pack_start(GTK_BOX(content), d.name, FALSE, FALSE, 0);

   g_signal_connect(gtk_tree_view_get_selection(GTK_TREE_VIEW(d.famview)),
                    "changed", G_CALLBACK(font_on_family), NULL);
   g_signal_connect(gtk_tree_view_get_selection(GTK_TREE_VIEW(d.styview)),
                    "changed", G_CALLBACK(font_on_style), NULL);
   g_signal_connect(gtk_tree_view_get_selection(GTK_TREE_VIEW(d.sizeview)),
                    "changed", G_CALLBACK(font_on_size_list), NULL);
   g_signal_connect(d.spin, "value-changed", G_CALLBACK(font_on_spin), NULL);

   gtk_dialog_add_button(GTK_DIALOG(dlg), "_Cancel", GTK_RESPONSE_CANCEL);
   gtk_dialog_add_button(GTK_DIALOG(dlg), "_OK", GTK_RESPONSE_OK);
   gtk_dialog_set_default_response(GTK_DIALOG(dlg), GTK_RESPONSE_OK);

   font_cur = &d;
   gtk_spin_button_set_value(GTK_SPIN_BUTTON(d.spin),
                             size && *size > 0.0 ? *size : 12.0);
   font_on_spin(GTK_SPIN_BUTTON(d.spin), NULL);
   font_pick(&d, name && *name ? name : "Times-Roman", 0.0);
   gtk_widget_show_all(dlg);
   font_dialog = dlg;
   r = gtk_dialog_run(GTK_DIALOG(dlg));
   font_dialog = NULL;
   if(r == GTK_RESPONSE_OK)
   {
      if(name && namelen > 0) snprintf(name, (size_t)namelen, "%s",
                                       font_psname(&d));
      if(size) *size = gtk_spin_button_get_value(GTK_SPIN_BUTTON(d.spin));
      *result = 1;
   }
   font_cur = NULL;
   gtk_widget_destroy(dlg);
   g_object_unref(d.fams);
   g_object_unref(d.stys);
   g_object_unref(d.sizes);
   g_free(d.sample);
   if(was && was->native) gtk_window_present(GTK_WINDOW(
                                            ((struct NWin *)was->native)->top));
   while(gtk_events_pending()) gtk_main_iteration_do(FALSE);
   return(TRUE);
}

BOOL shim_native_dialogs(void)
{
   return(gtk_up ? TRUE : FALSE);
}

/* ================================================================ */
/* Event script (AMIGA_EVENT_SCRIPT)                                 */
/* ================================================================ */
static FILE   *script = NULL;
static int     script_open = 0;
static guint32 script_until = 0;
static int     script_line = 0;

static void script_fail(const char *what, const char *line)
{
   fprintf(stderr, "amigashim: event script line %d: %s: %s\n", script_line,
           what, line);
}

/* The front-most window at a screen position */
static struct NWin *window_at(int x, int y)
{
   struct NWin *n, *best = NULL;
   for(n = windows; n; n = n->next)
   {
      struct Window *w = &n->sw->window;
      if(x < w->LeftEdge || y < w->TopEdge || x >= w->LeftEdge + w->Width ||
         y >= w->TopEdge + w->Height) continue;
      if(!best || n->sw->layer.z > best->sw->layer.z) best = n;
   }
   return(best);
}

/* A click on a GTK widget at a screen position, as GTK would do it */
static BOOL click_widget(struct NWin *n, int x, int y)
{
   struct Window *w = &n->sw->window;
   struct NGad *ng;
   int wx = x - w->LeftEdge, wy = y - w->TopEdge;
   for(ng = n->gads; ng; ng = ng->next)
   {
      if(!ng->w || wx < ng->x || wy < ng->y || wx >= ng->x + ng->wd ||
         wy >= ng->y + ng->ht) continue;
      if(!gtk_widget_is_sensitive(ng->w)) return(TRUE);
      switch(ng->kind)
      {
      case SHIM_GK_STRING:
         gtk_widget_grab_focus(ng->w);
         break;
      case SHIM_GK_CYCLE:
      {
         int a = gtk_combo_box_get_active(GTK_COMBO_BOX(ng->w));
         gtk_combo_box_set_active(GTK_COMBO_BOX(ng->w),
                                  ng->ncycle ? (a + 1) % ng->ncycle : 0);
         break;
      }
      case SHIM_GK_PROP:
      {
         struct PropInfo *pi = ng->g->SpecialInfo;
         double f = (pi->Flags & FREEHORIZ)
                    ? (double)(wx - ng->x) / (ng->wd > 1 ? ng->wd - 1 : 1)
                    : (double)(wy - ng->y) / (ng->ht > 1 ? ng->ht - 1 : 1);
         gtk_range_set_value(GTK_RANGE(ng->w), f * MAXPOT);
         break;
      }
      default:
         gtk_button_clicked(GTK_BUTTON(ng->w));
         break;
      }
      return(TRUE);
   }
   return(FALSE);
}

/* The entry that has the keyboard in the active window, if any */
static GtkWidget *focused_entry(void)
{
   struct ShimWindow *sw = shim_active_window();
   struct NWin *n = sw ? sw->native : NULL;
   GtkWidget *f = n ? gtk_window_get_focus(GTK_WINDOW(n->top)) : NULL;
   return(f && GTK_IS_ENTRY(f) ? f : NULL);
}

static int script_key(struct ShimScreen *s, const char *name)
{
   static const struct { const char *n; UWORD raw; UBYTE a; } keys[] = {
      {"return", 0x44, 13}, {"escape", 0x45, 27}, {"backspace", 0x41, 8},
      {"delete", 0x46, 127}, {"tab", 0x42, 9}, {"up", 0x4C, 0},
      {"down", 0x4D, 0}, {"right", 0x4E, 0}, {"left", 0x4F, 0},
   };
   GtkWidget *e = focused_entry();
   size_t i;
   if(e && !strcmp(name, "return")) { gtk_widget_activate(e); return(1); }
   if(e && !strcmp(name, "tab"))
   {
      gtk_widget_child_focus(gtk_widget_get_toplevel(e), GTK_DIR_TAB_FORWARD);
      return(1);
   }
   if(e && !strcmp(name, "backspace"))
   {
      gint p = gtk_editable_get_position(GTK_EDITABLE(e));
      if(p > 0) gtk_editable_delete_text(GTK_EDITABLE(e), p - 1, p);
      return(1);
   }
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

/* Position of item x in the list from first, counted from 1 */
static int item_number(struct MenuItem *first, struct MenuItem *x)
{
   int n = 1;
   for(; first && first != x; first = first->NextItem) n++;
   return(first ? n : 0);
}

/* A menu item by its labels: "Project/Open..."; "#n" is the n'th item
 * (from 1) in its menu, for items that are pictures: "Lines/Style/#3" */
static BOOL script_pick(const char *path)
{
   struct ShimWindow *sw = shim_active_window();
   struct NWin *n = sw ? sw->native : NULL;
   char **parts;
   guint i;
   int   depth, k;
   BOOL  done = FALSE;

   if(!n || !n->mitems->len)
      for(n = windows; n && !n->mitems->len; n = n->next) ;
   if(!n) return(FALSE);
   sync_menus(n);
   parts = g_strsplit(path, "/", 4);
   depth = (int)g_strv_length(parts);
   for(i = 0; i < n->mitems->len && !done; i++)
   {
      GtkWidget       *mi = g_ptr_array_index(n->mitems, i);
      struct Menu     *mu = g_object_get_data(G_OBJECT(mi), "amiga-menu");
      struct MenuItem *it = g_object_get_data(G_OBJECT(mi), "amiga-item");
      struct MenuItem *sub = g_object_get_data(G_OBJECT(mi), "amiga-sub");
      char *names[3] = {NULL, NULL, NULL};
      int   have = sub ? 3 : it ? 2 : 1;
      if(have != depth || !mu) continue;
      names[0] = utf8((const char *)mu->MenuName);
      if(it) names[1] = item_label(it);
      if(sub) names[2] = item_label(sub);
      for(k = 0; k < depth; k++)
      {
         if(parts[k][0] == '#' && k > 0)
         {
            int want = atoi(parts[k] + 1);
            if(k == 1 && item_number(mu->FirstItem, it) == want) continue;
            if(k == 2 && item_number(it->SubItem, sub) == want) continue;
            break;
         }
         if(!names[k] || strcmp(g_strstrip(names[k]), parts[k])) break;
      }
      if(k == depth)
      {
         if(!gtk_widget_is_sensitive(mi))
            fprintf(stderr, "amigashim: event script: %s is disabled\n",
                    path);
         else
            gtk_menu_item_activate(GTK_MENU_ITEM(mi));
         done = TRUE;
      }
      for(k = 0; k < 3; k++) g_free(names[k]);
   }
   g_strfreev(parts);
   return(done);
}

/* A menu ("Lines") or sub-menu ("Lines/Fills") as a list of what its
 * items show (labels, pictures, ticks, shortcuts), written as a PNG:
 * a check of what the menu bar was built from (menus are not drawn
 * while they are not popped up) */
static BOOL dump_menu(const char *spec)
{
   struct ShimWindow *sw = shim_active_window();
   struct NWin *n = sw ? sw->native : NULL;
   char path[512], name[256], *slash;
   GtkWidget *off, *box;
   cairo_surface_t *surf;
   cairo_t *cr;
   GtkAllocation a;
   guint i;
   int ok = 0, rows = 0;

   if(sscanf(spec, "%255s %511s", name, path) != 2) return(FALSE);
   if(!n || !n->mitems->len)
      for(n = windows; n && !n->mitems->len; n = n->next) ;
   if(!n) return(FALSE);
   sync_menus(n);
   slash = strchr(name, '/');
   if(slash) *slash++ = 0;
   off = gtk_offscreen_window_new();
   box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 2);
   gtk_container_set_border_width(GTK_CONTAINER(box), 4);
   gtk_container_add(GTK_CONTAINER(off), box);
   for(i = 0; i < n->mitems->len; i++)
   {
      GtkWidget       *mi = g_ptr_array_index(n->mitems, i), *row, *w;
      struct Menu     *mu = g_object_get_data(G_OBJECT(mi), "amiga-menu");
      struct MenuItem *it = g_object_get_data(G_OBJECT(mi), "amiga-item");
      struct MenuItem *sub = g_object_get_data(G_OBJECT(mi), "amiga-sub");
      struct MenuItem *x = sub ? sub : it;
      char *mname, *iname, *label, tick[8] = "  ";
      if(!mu || !it) continue;
      mname = utf8((const char *)mu->MenuName);
      iname = item_label(it);
      if(strcmp(g_strstrip(mname), name) ||
         (slash ? !sub || !iname || strcmp(iname, slash) : sub != NULL))
      {
         g_free(mname); g_free(iname);
         continue;
      }
      g_free(mname); g_free(iname);
      row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
      if(GTK_IS_CHECK_MENU_ITEM(mi))
         strcpy(tick, gtk_check_menu_item_get_active(GTK_CHECK_MENU_ITEM(mi))
                ? (gtk_check_menu_item_get_draw_as_radio(
                      GTK_CHECK_MENU_ITEM(mi)) ? "\u25CF" : "\u2713") : "  ");
      gtk_box_pack_start(GTK_BOX(row), gtk_label_new(tick), FALSE, FALSE, 0);
      label = item_label(x);
      if(label)
         w = gtk_label_new(label);
      else
         w = image_widget(screen_of(n->sw), (struct Image *)x->ItemFill,
                          n->ux, n->uy);
      g_free(label);
      if(w) gtk_box_pack_start(GTK_BOX(row), w, FALSE, FALSE, 0);
      if((x->Flags & COMMSEQ) && x->Command)
      {
         char acc[16];
         snprintf(acc, sizeof(acc), "Ctrl+%c", toupper((unsigned char)x->Command));
         gtk_box_pack_end(GTK_BOX(row), gtk_label_new(acc), FALSE, FALSE, 0);
      }
      if(x->SubItem)
         gtk_box_pack_end(GTK_BOX(row), gtk_label_new("\u25B6"), FALSE, FALSE,
                          0);
      gtk_widget_set_sensitive(row, gtk_widget_get_sensitive(mi));
      gtk_box_pack_start(GTK_BOX(box), row, FALSE, FALSE, 0);
      rows++;
   }
   gtk_widget_show_all(off);
   for(i = 0; i < 20; i++) gtk_main_iteration_do(FALSE);
   gtk_widget_get_allocation(box, &a);
   if(rows && a.width > 0 && a.height > 0)
   {
      surf = cairo_image_surface_create(CAIRO_FORMAT_RGB24, a.width + 8,
                                        a.height + 8);
      cr = cairo_create(surf);
      cairo_set_source_rgb(cr, 1, 1, 1);
      cairo_paint(cr);
      gtk_widget_draw(box, cr);
      cairo_destroy(cr);
      ok = cairo_surface_write_to_png(surf, path) == CAIRO_STATUS_SUCCESS;
      cairo_surface_destroy(surf);
   }
   gtk_widget_destroy(off);
   return(ok);
}

/* Every window at its place on the screen */
static BOOL dump(const char *path)
{
   struct ShimScreen *s = shim_front_screen();
   struct GScreen    *gs = s ? s->display : NULL;
   cairo_surface_t   *surf;
   cairo_t           *cr;
   struct NWin       *order[64], *n;
   int  nw = 0, i, j, W, H, ok, dx[64], dy[64];
   size_t len = strlen(path);

   if(!s || !gs) return(FALSE);
   for(n = windows; n && nw < 64; n = n->next)
      if(screen_of(n->sw) == s) order[nw++] = n;
   for(i = 1; i < nw; i++)                      /* back to front */
      for(j = i; j > 0 && order[j - 1]->sw->layer.z > order[j]->sw->layer.z;
           j--)
      {
         n = order[j]; order[j] = order[j - 1]; order[j - 1] = n;
      }
   if(!nw) return(FALSE);
   present_all();
   while(gtk_events_pending()) gtk_main_iteration_do(FALSE);
   /* each window at its offset from the first in its own pixels, as
      place() puts it (menu bar included), all moved to show them all */
   {
      struct Window *rw = &(root && screen_of(root->sw) == s ? root
                                                              : order[0])
                            ->sw->window;
      int minx = 0, miny = 0, maxx = 0, maxy = 0;
      for(i = 0; i < nw; i++)
      {
         struct Window *w = &order[i]->sw->window;
         GtkAllocation a, mb;
         int x = (w->LeftEdge + w->BorderLeft - rw->LeftEdge -
                  rw->BorderLeft) * order[i]->sx;
         int y = (w->TopEdge + w->BorderTop - rw->TopEdge -
                  rw->BorderTop) * order[i]->sy;
         gtk_widget_get_allocation(order[i]->box, &a);
         gtk_widget_get_allocation(order[i]->menubar, &mb);
         if(gtk_widget_get_visible(order[i]->menubar)) y -= mb.height;
         dx[i] = x; dy[i] = y;
         if(!i || x < minx) minx = x;
         if(!i || y < miny) miny = y;
         if(!i || x + a.width > maxx)  maxx = x + a.width;
         if(!i || y + a.height > maxy) maxy = y + a.height;
      }
      for(i = 0; i < nw; i++) { dx[i] -= minx - 8; dy[i] -= miny - 8; }
      W = maxx - minx + 16;
      H = maxy - miny + 16;
   }
   surf = cairo_image_surface_create(CAIRO_FORMAT_RGB24, W, H);
   cr = cairo_create(surf);
   cairo_set_source_rgb(cr, 0.3, 0.3, 0.3);
   cairo_paint(cr);
   for(i = 0; i < nw; i++)
   {
      int x = dx[i], y = dy[i];
      cairo_save(cr);
      cairo_translate(cr, x, y);
      {
         /* the theme's window background under it */
         GtkStyleContext *sc = gtk_widget_get_style_context(order[i]->top);
         GtkAllocation a;
         gtk_widget_get_allocation(order[i]->box, &a);
         gtk_render_background(sc, cr, 0, 0, a.width, a.height);
      }
      gtk_widget_draw(order[i]->box, cr);
      cairo_restore(cr);
   }
   cairo_destroy(cr);
   cairo_surface_flush(surf);
   if(len > 4 && !g_ascii_strcasecmp(path + len - 4, ".png"))
      ok = cairo_surface_write_to_png(surf, path) == CAIRO_STATUS_SUCCESS;
   else
   {
      FILE *fp = fopen(path, "wb");
      unsigned char *d = cairo_image_surface_get_data(surf);
      int stride = cairo_image_surface_get_stride(surf), x, y;
      ok = fp != NULL;
      if(fp)
      {
         fprintf(fp, "P6\n%d %d\n255\n", W, H);
         for(y = 0; y < H; y++)
            for(x = 0; x < W; x++)
            {
               guint32 v = ((guint32 *)(d + (size_t)y * stride))[x];
               putc((int)(v >> 16) & 0xFF, fp);
               putc((int)(v >> 8) & 0xFF, fp);
               putc((int)v & 0xFF, fp);
            }
         ok = fclose(fp) == 0;
      }
   }
   cairo_surface_destroy(surf);
   return(ok);
}

BOOL shim_display_dump(const char *path)
{
   return(dump(path));
}

static void script_mouse(struct ShimScreen *s, const char *cmd, int x, int y)
{
   struct NWin *n = window_at(x, y);
   BOOL r = cmd[0] == 'r', d = strstr(cmd, "down") != NULL;
   if(n) shim_input_target(n->sw);
   if(!strcmp(cmd, "move")) shim_input_mouse(s, x, y, 0);
   else if(!strcmp(cmd, "click"))
   {
      if(!n || !click_widget(n, x, y))
      {
         shim_input_mouse(s, x, y, 0);
         shim_input_button(s, SHIM_LBUTTON, TRUE, x, y,
                           IEQUALIFIER_LEFTBUTTON);
         shim_input_button(s, SHIM_LBUTTON, FALSE, x, y, 0);
      }
      else if(n)
         shim_input_activate(n->sw);
   }
   else
   {
      shim_input_mouse(s, x, y, 0);
      shim_input_button(s, r ? SHIM_RBUTTON : SHIM_LBUTTON, d, x, y,
                        d ? (r ? IEQUALIFIER_RBUTTON
                               : IEQUALIFIER_LEFTBUTTON) : 0);
   }
   shim_input_target(NULL);
}

/* Run script commands; `idle` is TRUE when called from Wait() */
static void script_step(BOOL idle)
{
   char  line[512], cmd[32], *arg;
   struct ShimScreen *s;
   int   x1, y1;

   if(!script_open)
   {
      const char *path = getenv("AMIGA_EVENT_SCRIPT");
      script_open = 1;
      if(path && *path && !(script = fopen(path, "r")))
         fprintf(stderr, "amigashim: cannot read event script %s: %s\n",
                 path, strerror(errno));
   }
   if(!script) return;
   if(script_until && (gint32)(now_ms() - script_until) < 0) return;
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
         script_until = now_ms() + (guint32)atoi(arg);
         if(!script_until) script_until = 1;
         return;
      }
      if(!strcmp(cmd, "dump") || !strcmp(cmd, "dumpfine"))
      {
         if(!dump(arg)) script_fail("cannot write", arg);
         continue;
      }
      if(!strcmp(cmd, "quit")) exit(atoi(arg));
      if(!strcmp(cmd, "size"))
      {
         int sw = 0, sh = 0, tw, th, used = 0;
         struct NWin *t = root;
         GtkAllocation a;
         if(!root || sscanf(arg, "%d %d%n", &sw, &sh, &used) != 2)
         {
            script_fail("bad size", line);
            continue;
         }
         arg += used;
         while(*arg == ' ' || *arg == '\t') arg++;
         if(*arg)
            for(t = windows; t; t = t->next)
               if(t->sw->window.Title &&
                  strstr((const char *)t->sw->window.Title, arg))
                  break;
         if(!t)
         {
            script_fail("no such window", line);
            continue;
         }
         gtk_widget_get_allocation(t->area, &a);
         gtk_window_get_size(GTK_WINDOW(t->top), &tw, &th);
         gtk_window_resize(GTK_WINDOW(t->top), tw + sw - a.width,
                           th + sh - a.height);
         continue;
      }
      if(!strcmp(cmd, "dumpdialog"))
      {
         /* the open message box (or file chooser) as a PNG */
         GtkWidget *dlg = msg_dialog ? msg_dialog :
                          pal_dialog ? pal_dialog :
                          font_dialog ? font_dialog : file_dialog;
         cairo_surface_t *surf;
         cairo_t *cr;
         int  w, h;
         if(!dlg)
         {
            fseek(script, pos, SEEK_SET);
            script_line--;
            script_until = now_ms() + 20;
            return;
         }
         while(gtk_events_pending()) gtk_main_iteration_do(FALSE);
         w = gtk_widget_get_allocated_width(dlg);
         h = gtk_widget_get_allocated_height(dlg);
         surf = cairo_image_surface_create(CAIRO_FORMAT_RGB24, w, h);
         cr = cairo_create(surf);
         gtk_widget_draw(dlg, cr);
         cairo_destroy(cr);
         if(cairo_surface_write_to_png(surf, arg) != CAIRO_STATUS_SUCCESS)
            script_fail("cannot write", arg);
         cairo_surface_destroy(surf);
         continue;
      }
      if(!strcmp(cmd, "palette"))
      {
         int n = -1, cr = -1, cg = -1, cb = -1;
         if(!pal_dialog || !pal_cur)
         {
            fseek(script, pos, SEEK_SET);
            script_line--;
            script_until = now_ms() + 20;
            return;
         }
         if(sscanf(arg, "%d %d %d %d", &n, &cr, &cg, &cb) < 1)
         {
            script_fail("bad palette", line);
            continue;
         }
         pal_select(pal_cur, n);
         if(cb >= 0)
         {
            gtk_spin_button_set_value(GTK_SPIN_BUTTON(pal_cur->spin[0]), cr);
            gtk_spin_button_set_value(GTK_SPIN_BUTTON(pal_cur->spin[1]), cg);
            gtk_spin_button_set_value(GTK_SPIN_BUTTON(pal_cur->spin[2]), cb);
         }
         continue;
      }
      if(!strcmp(cmd, "font"))
      {
         char   fname[128];
         double fsize = 0.0;
         if(!font_dialog || !font_cur)
         {
            fseek(script, pos, SEEK_SET);
            script_line--;
            script_until = now_ms() + 20;
            return;
         }
         if(sscanf(arg, "%127s %lf", fname, &fsize) < 1)
         {
            script_fail("bad font", line);
            continue;
         }
         font_pick(font_cur, fname, fsize);
         continue;
      }
      if(!strcmp(cmd, "reply") && (pal_dialog || font_dialog))
      {
         GtkWidget *dlg = pal_dialog ? pal_dialog : font_dialog;
         pal_dialog = font_dialog = NULL;
         gtk_dialog_response(GTK_DIALOG(dlg), atoi(arg) ? GTK_RESPONSE_OK
                                                        : GTK_RESPONSE_CANCEL);
         return;
      }
      if(!strcmp(cmd, "reply"))
      {
         GtkWidget *dlg = msg_dialog;
         if(!dlg)
         {
            fseek(script, pos, SEEK_SET);
            script_line--;
            script_until = now_ms() + 20;
            return;
         }
         msg_dialog = NULL;
         gtk_dialog_response(GTK_DIALOG(dlg), atoi(arg) ? GTK_RESPONSE_YES
                                                        : GTK_RESPONSE_NO);
         return;
      }
      if(!strcmp(cmd, "dumpmenu"))
      {
         if(!dump_menu(arg)) script_fail("cannot show or write", arg);
         continue;
      }
      if(!strcmp(cmd, "file"))
      {
         if(!file_dialog)
         {
            /* not open yet: try again later */
            fseek(script, pos, SEEK_SET);
            script_line--;
            script_until = now_ms() + 20;
            return;
         }
         {
            GtkWidget *dlg = file_dialog;
            file_dialog = NULL;          /* the script waits for it to go */
            if(*arg)
            {
               char *cwd = g_get_current_dir();
               g_free(file_answer);
               file_answer = g_path_is_absolute(arg) ? g_strdup(arg)
                             : g_build_filename(cwd, arg, NULL);
               g_free(cwd);
               gtk_dialog_response(GTK_DIALOG(dlg), SCRIPT_RESPONSE);
            }
            else
               gtk_dialog_response(GTK_DIALOG(dlg), GTK_RESPONSE_CANCEL);
         }
         return;
      }
      if(!strcmp(cmd, "type"))
      {
         GtkWidget *e = focused_entry();
         if(e)
         {
            char *u = utf8(arg);
            gint p = gtk_editable_get_position(GTK_EDITABLE(e));
            gtk_editable_insert_text(GTK_EDITABLE(e), u, -1, &p);
            gtk_editable_set_position(GTK_EDITABLE(e), p);
            g_free(u);
            return;
         }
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
      if(!strcmp(cmd, "pick"))
      {
         if(!script_pick(arg)) script_fail("no such menu item", arg);
         return;
      }
      if(sscanf(arg, "%d %d", &x1, &y1) == 2 &&
         (!strcmp(cmd, "move") || !strcmp(cmd, "click") ||
          !strcmp(cmd, "down") || !strcmp(cmd, "up") ||
          !strcmp(cmd, "rdown") || !strcmp(cmd, "rup")))
      {
         script_mouse(s, cmd, x1, y1);
         return;
      }
      if(sscanf(arg, "%d %d", &x1, &y1) == 2 && !strcmp(cmd, "wheel"))
      {
         struct NWin *n = window_at(x1, y1);
         BOOL up = strstr(arg, "up") != NULL;
         if(n) shim_input_target(n->sw);
         shim_input_mouse(s, x1, y1, 0);
         if(!shim_input_wheel(s, up))
         {
            UWORD k = up ? 0x7A : 0x7B;
            shim_input_key(s, k, 0, 0);
            shim_input_key(s, (UWORD)(k | IECODE_UP_PREFIX), 0, 0);
         }
         shim_input_target(NULL);
         return;
      }
      script_fail("cannot understand", line);
   }
}

/* During gtk_dialog_run() (the file chooser) the program waits in it:
 * keep the script going */
static gboolean script_timer(gpointer data)
{
   (void)data;
   if(file_dialog || msg_dialog || pal_dialog || font_dialog)
      script_step(TRUE);
   return(G_SOURCE_CONTINUE);
}

/* ================================================================ */
/* Pumping                                                           */
/* ================================================================ */
static guint32 last_tick = 0, last_present = 0, last_poll = 0;
static int     timed_out;

static gboolean on_timeout(gpointer data)
{
   (void)data;
   timed_out = 1;
   return(G_SOURCE_REMOVE);
}

void shim_display_pump(int timeout_ms)
{
   static guint script_source = 0;
   guint32 now;
   int     i;
   struct NWin *n;

   if(!gtk_up) return;
   shim_free_replied();
   if(!script_source && getenv("AMIGA_EVENT_SCRIPT"))
      script_source = g_timeout_add(20, script_timer, NULL);
   for(n = windows; n; n = n->next)
      if(n->gadgets_dirty) sync_gadgets(n);
   if(timeout_ms > 0 && !script_until && script) timeout_ms = 1;
   if(timeout_ms > 0)
   {
      guint id;
      timed_out = 0;
      id = g_timeout_add((guint)timeout_ms, on_timeout, NULL);
      g_main_context_iteration(NULL, TRUE);
      if(!timed_out) g_source_remove(id);
   }
   for(i = 0; i < 200 && g_main_context_iteration(NULL, FALSE); i++) ;
   now = now_ms();
   if(now - last_tick >= 100)
   {
      last_tick = now;
      shim_input_tick();
   }
   if(shim_gfx_dirty && now - last_present >= 15)
   {
      last_present = now;
      present_all();
   }
}

static void wait_hook(void)
{
   if(gtk_up && shim_gfx_dirty)
   {
      present_all();
      last_present = now_ms();
   }
   script_step(TRUE);
   shim_display_pump(20);
}

/* Called (exec lock held) when the waiting task is signalled */
static void wake_hook(void)
{
   if(gtk_up) g_main_context_wakeup(NULL);
}

/* GetMsg() found the port empty: a program polling in a loop (AMPlot
 * checks for an abort at each step of a fitted curve). Pumping can take
 * tens of milliseconds (showing the window, GTK's own drawing), so the
 * gap to the next pump is nine times as long as this one took: polling
 * takes at most a tenth of the time, and input still arrives within a
 * fraction of a second */
static void poll_hook(void)
{
   static guint32 gap = 5;
   guint32 now = now_ms(), took;
   if(now - last_poll < gap) return;
   script_step(FALSE);
   shim_display_pump(0);
   last_poll = now_ms();
   took = last_poll - now;
   gap = 5 + 9 * (took < 30 ? took : 30);
}

/* A buffer swap: show it now, then keep to AMIGA_FPS */
void shim_display_frame(void)
{
   static int    fps = -1;
   static gint64 next = 0;
   gint64 now;

   if(!gtk_up) return;
   if(fps < 0) fps = env_int("AMIGA_FPS", 50, 0, 1000);
   present_all();
   last_present = now_ms();
   script_step(FALSE);
   shim_display_pump(0);
   if(!fps) return;
   now = g_get_monotonic_time();
   if(next > now && next - now < 1000000)
   {
      g_usleep((gulong)(next - now));
      next += 1000000 / fps;
   }
   else
      next = now + 1000000 / fps;
}
