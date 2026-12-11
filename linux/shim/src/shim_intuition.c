/* intuition.library: screens, windows, IDCMP input, requesters and text.
 * Gadgets are in shim_gadgets.c, menus in shim_menus.c, the display in
 * amiga_gtk.c or amiga_sdl.c; the drawing model is described in
 * shim_internal.h.
 *
 * Look: Intuition 2.0-like, drawn with the screen's DrawInfo pens
 * (SA_Pens) and the built-in 8x8 font. With the GTK backend
 * (shim_native()), windows, menus, the gadgets it knows and
 * AutoRequest() are the desktop's own instead (amiga_gtk.c).
 *
 * Differences from the Amiga that a program could notice:
 *  - Windows have drag bars and close gadgets but no depth or sizing
 *    gadgets; windows can not be resized.
 *  - AutoRequest() sizes its window to fit its text and centres it on
 *    the screen (a desktop message box with the GTK backend); like 2.0 it draws the texts in the screen's TEXTPEN,
 *    whatever pens the IntuiTexts give.
 *  - GIMMEZEROZERO, SUPER_BITMAP and custom screen bitmaps are not
 *    supported (no program here uses them).
 *  - Closing the host window sends CLOSEWINDOW to the active window if it
 *    asked for it, and otherwise ends the program.
 *  - When the active window closes, the open window that was active most
 *    recently becomes active again (Intuition leaves no window active):
 *    after a requester window, the window it was opened from has the
 *    keyboard and menus again without a click. */
#include <stdarg.h>
#include <strings.h>
#include <sys/time.h>
#include "shim_backend.h"
#include "shim_internal.h"
#include <amiga_host.h>

/* WA_HostPixels for the window being opened (OpenWindowTagList()) */
static int next_host = 0;

/* HostDisplaySize(): the desktop's room for windows, in its own pixels
 * (0 x 0 where windows do not open on the desktop, as with SDL) */
void HostDisplaySize(LONG *width, LONG *height)
{
   int w = 0, h = 0;
   shim_display_host_size(&w, &h);
   if(width)  *width  = w;
   if(height) *height = h;
}

/* HostFontRequest() and HostDialogs() (amiga_host.h) */
LONG HostFontRequest(struct Window *window, CONST_STRPTR title,
                     STRPTR name, LONG namelen, double *size,
                     CONST_STRPTR sample)
{
   int r = 0;
   if(!shim_native_font_request(window, (const char *)title, (char *)name,
                                (int)namelen, size, (const char *)sample, &r))
      return(-1);
   return(r);
}

BOOL HostDialogs(void)
{
   return(shim_native_dialogs());
}

/* HostPaletteRequest() (amiga_host.h) */
LONG HostPaletteRequest(struct Window *window, CONST_STRPTR title,
                        LONG first, LONG count, LONG current)
{
   int r = -1;
   if(!shim_native_palette_request(window, (const char *)title, (int)first,
                                   (int)count, (int)current, &r))
      return(-2);
   return(r);
}

double HostScale(void)
{
   return((double)shim_display_host_scale());
}

struct ShimScreen *shim_screens = NULL;      /* front screen first */
struct ShimWindow *shim_windows = NULL;

static struct ShimWindow *active = NULL;
static struct ShimReq    *requests = NULL;
static struct ShimScreen *workbench = NULL;
static int    mouse_x = 0, mouse_y = 0;      /* on the front screen  */

/* Dragging a window by its drag bar */
static struct ShimWindow *drag = NULL;
static int    drag_dx, drag_dy;

/* A left press taken by a gadget, requester or the drag bar: its
 * release is not reported as SELECTUP either. */
static int    press_taken = 0;

/* Replied IntuiMessages come back here and are freed. */
static struct MsgPort reply_port;
static int    reply_port_ready = 0;

#define BAR_HEIGHT 10            /* Screen->BarHeight (bar is 11 rows) */
#define TITLE_HEIGHT 11          /* window title bar                   */
#define CLOSE_WIDTH 18

/* ================================================================ */
/* Small helpers                                                     */
/* ================================================================ */
struct ShimScreen *shim_front_screen(void)
{
   return(shim_screens);
}

struct ShimWindow *shim_window_of(struct Window *w)
{
   return((struct ShimWindow *)w);   /* struct Window is first */
}

static struct ShimScreen *screen_of(struct Screen *s)
{
   return((struct ShimScreen *)s);   /* struct Screen is first */
}

UWORD shim_pen(struct ShimScreen *s, int which)
{
   return(which >= 0 && which < SHIM_NPENS ? s->pens[which] : 1);
}

static void timestamp(ULONG *secs, ULONG *micros)
{
   struct timeval tv;
   gettimeofday(&tv, NULL);
   *secs   = (ULONG)tv.tv_sec;
   *micros = (ULONG)tv.tv_usec;
}

void CurrentTime(ULONG *seconds, ULONG *micros)
{
   ULONG s, m;
   timestamp(&s, &m);
   if(seconds) *seconds = s;
   if(micros)  *micros  = m;
}

/* The Preferences default double-click time, 0.5 s */
BOOL DoubleClick(ULONG sSeconds, ULONG sMicros, ULONG cSeconds,
                 ULONG cMicros)
{
   long long d = ((long long)cSeconds - (long long)sSeconds) * 1000000LL +
                 ((long long)cMicros - (long long)sMicros);
   return(d >= 0 && d <= 500000LL);
}

static int wb_height(void)
{
   const char *d = getenv("AMIGA_DISPLAY");
   return(d && !strcasecmp(d, "NTSC") ? 200 : 256);
}

/* AMIGA_WBSIZE=WxH changes the size reported for the Workbench screen */
static void wb_size(int *w, int *h)
{
   const char *v = getenv("AMIGA_WBSIZE");
   int a, b;
   *w = 640;
   *h = wb_height();
   if(v && sscanf(v, "%dx%d", &a, &b) == 2 && a >= 160 && b >= 100 &&
      a <= 4096 && b <= 4096)
   {
      *w = a;
      *h = b;
   }
}

/* ================================================================ */
/* IDCMP                                                             */
/* ================================================================ */
static void reply_port_init(void)
{
   if(reply_port_ready) return;
   memset(&reply_port, 0, sizeof(reply_port));
   reply_port.mp_Node.ln_Type = NT_MSGPORT;
   reply_port.mp_Flags = PA_IGNORE;
   NewList(&reply_port.mp_MsgList);
   reply_port_ready = 1;
}

void shim_free_replied(void)
{
   struct Node *n;
   if(!reply_port_ready) return;
   Forbid();
   while((n = RemHead(&reply_port.mp_MsgList)) != NULL) free(n);
   Permit();
}

/* Is a message of this class waiting, unread, at the window's port? */
static struct IntuiMessage *pending(struct Window *w, ULONG class)
{
   struct Node *n;
   for(n = w->UserPort->mp_MsgList.lh_Head; n && n->ln_Succ; n = n->ln_Succ)
      if(((struct IntuiMessage *)n)->Class == class)
         return((struct IntuiMessage *)n);
   return(NULL);
}

void shim_idcmp(struct Window *w, ULONG class, UWORD code, UWORD qual,
                APTR iaddress)
{
   struct IntuiMessage *m;

   if(!w || !w->UserPort || !(w->IDCMPFlags & class)) return;
   reply_port_init();
   /* Do not let pointer movement and timer ticks pile up */
   if(class == MOUSEMOVE || class == INTUITICKS)
   {
      Forbid();
      m = pending(w, class);
      if(m)
      {
         m->MouseX = w->MouseX;
         m->MouseY = w->MouseY;
         m->Qualifier = qual;
         Permit();
         return;
      }
      Permit();
   }
   if(!(m = calloc(1, sizeof(*m)))) return;
   m->ExecMessage.mn_ReplyPort = &reply_port;
   m->ExecMessage.mn_Length    = sizeof(*m);
   m->Class       = class;
   m->Code        = code;
   m->Qualifier   = qual;
   m->IAddress    = iaddress;
   m->MouseX      = w->MouseX;
   m->MouseY      = w->MouseY;
   m->IDCMPWindow = w;
   timestamp(&m->Seconds, &m->Micros);
   PutMsg(w->UserPort, &m->ExecMessage);
}

/* Throw away messages the program has not read yet. */
static void flush_port(struct MsgPort *port)
{
   struct Node *n;
   Forbid();
   while((n = RemHead(&port->mp_MsgList)) != NULL) free(n);
   Permit();
}

/* ================================================================ */
/* Screens                                                           */
/* ================================================================ */
static const UWORD default_colors[32] = {
   0xAAA, 0x000, 0xFFF, 0x68B, 0xF00, 0x0F0, 0x00F, 0xFF0,
   0x0FF, 0xF0F, 0x777, 0xF80, 0x8F0, 0x08F, 0xCCC, 0x444,
   0x000, 0xE44, 0x000, 0xEEC, 0x555, 0x999, 0xBBB, 0xDDD,
   0x800, 0x080, 0x008, 0x880, 0x088, 0x808, 0x840, 0x048
};

static void draw_screen_bar(struct ShimScreen *s)
{
   struct RastPort *rp = &s->screen.RastPort;
   int w = s->screen.Width;
   shim_rp_rect(rp, 0, 0, w - 1, BAR_HEIGHT - 1, SHIM_OP_PEN,
                shim_pen(s, SHIM_BLOCKPEN));
   shim_rp_line(rp, 0, BAR_HEIGHT, w - 1, BAR_HEIGHT, SHIM_OP_PEN,
                shim_pen(s, SHIM_SHADOWPEN));
   if(s->screen.Title)
   {
      const char *t = (const char *)s->screen.Title;
      int n = (int)strlen(t), max = (w - 8) / SHIM_FONT_W;
      shim_rp_text(rp, 4, 1, t, n < max ? n : max,
                   shim_pen(s, SHIM_DETAILPEN), 0, JAM1);
   }
}

/* Tags arrive as a TagItem list; walk it like utility's NextTagItem(). */
static struct TagItem *next_tag(struct TagItem **list)
{
   struct TagItem *t;
   while((t = *list) != NULL)
   {
      switch(t->ti_Tag)
      {
      case TAG_DONE: *list = NULL; return(NULL);
      case TAG_MORE: *list = (struct TagItem *)t->ti_Data; continue;
      case TAG_IGNORE: *list = t + 1; continue;
      case TAG_SKIP: *list = t + 1 + t->ti_Data; continue;
      default: *list = t + 1; return(t);
      }
   }
   return(NULL);
}

static struct ShimScreen *find_pub(const char *name)
{
   struct ShimScreen *s;
   for(s = shim_screens; s; s = s->next)
      if(s->pubname && !strcasecmp(s->pubname, name)) return(s);
   return(NULL);
}

/* The default public screen (SetDefaultPubScreen(); NULL: Workbench)
 * and the public screen modes (SetPubScreenModes()). */
static char  default_pubname[MAXPUBSCREENNAME + 1] = "";
static UWORD pubscreen_modes = 0;

static struct ShimScreen *shim_workbench(void);

/* The default public screen if it is open, else Workbench */
static struct ShimScreen *default_pub(void)
{
   struct ShimScreen *s = default_pubname[0] ? find_pub(default_pubname)
                                             : NULL;
   return(s ? s : shim_workbench());
}

static struct Screen *open_screen(struct NewScreen *ns, struct TagItem *tags)
{
   struct ShimScreen *s;
   struct TagItem    *t, *list = tags;
   int    w = ns ? ns->Width : -1, h = ns ? ns->Height : -1;
   int    depth = ns ? ns->Depth : 2;
   UWORD  modes = ns ? ns->ViewModes : HIRES;
   UWORD  type  = ns ? ns->Type : CUSTOMSCREEN;
   STRPTR title = ns ? ns->DefaultTitle : NULL;
   UWORD *pens = NULL;
   const char *pubname = NULL;
   BOOL   behind = FALSE, quiet = FALSE, showtitle = TRUE;
   ULONG *errorcode = NULL;
   int    detail = ns ? ns->DetailPen : 0, block = ns ? ns->BlockPen : 1;
   int    i, wbw, wbh;

   while((t = next_tag(&list)) != NULL)
   {
      switch(t->ti_Tag)
      {
      case SA_Width:     w = (int)(LONG)t->ti_Data; break;
      case SA_Height:    h = (int)(LONG)t->ti_Data; break;
      case SA_Depth:     depth = (int)t->ti_Data; break;
      case SA_Title:     title = (STRPTR)t->ti_Data; break;
      case SA_PubName:   pubname = (const char *)t->ti_Data; break;
      case SA_Pens:      pens = (UWORD *)t->ti_Data; break;
      case SA_Behind:    behind = t->ti_Data != 0; break;
      case SA_Quiet:     quiet = t->ti_Data != 0; break;
      case SA_ShowTitle: showtitle = t->ti_Data != 0; break;
      case SA_Type:      type = (UWORD)t->ti_Data; break;
      case SA_DetailPen: detail = (int)t->ti_Data; break;
      case SA_BlockPen:  block = (int)t->ti_Data; break;
      case SA_ErrorCode: errorcode = (ULONG *)t->ti_Data; break;
      case SA_DisplayID: modes = (UWORD)((modes & ~(HIRES | LACE)) |
                                 (t->ti_Data & (HIRES | LACE))); break;
      default: break;      /* SA_Font, SA_Overscan, ...: ignored */
      }
   }
   if(errorcode) *errorcode = 0;
   if(pubname && find_pub(pubname))
   {
      if(errorcode) *errorcode = 2;               /* OSERR_PUBNOTUNIQUE */
      return(NULL);
   }
   wb_size(&wbw, &wbh);
   if(w <= 0) w = (modes & HIRES) ? wbw : wbw / 2;
   if(h <= 0) h = (modes & LACE) ? wbh * 2 : wbh;
   if(depth < 1) depth = 1;
   if(depth > 8) depth = 8;
   if(w > 4096 || h > 4096) return(NULL);

   if(!(s = calloc(1, sizeof(*s)))) return(NULL);
   if(!shim_bm_alloc(&s->screen.BitMap, depth, w, h)) { free(s); return(NULL); }
   s->screen.Width  = (WORD)w;
   s->screen.Height = (WORD)h;
   s->screen.Flags  = (UWORD)((type & ~SCREENTYPE) |
                              ((type & SCREENTYPE) ? (type & SCREENTYPE)
                                                   : CUSTOMSCREEN));
   if(showtitle) s->screen.Flags |= SHOWTITLE;
   if(quiet)     s->screen.Flags |= SCREENQUIET;
   s->screen.Title = s->screen.DefaultTitle = title;
   s->screen.BarHeight   = BAR_HEIGHT;
   s->screen.BarVBorder  = 1;
   s->screen.BarHBorder  = 5;
   s->screen.MenuVBorder = 2;
   s->screen.MenuHBorder = 4;
   s->screen.WBorTop = 2; s->screen.WBorLeft = 4;
   s->screen.WBorRight = 4; s->screen.WBorBottom = 2;
   s->screen.Font = ns ? ns->Font : NULL;
   s->screen.DetailPen = (UBYTE)detail;
   s->screen.BlockPen  = (UBYTE)block;
   InitRastPort(&s->screen.RastPort);
   s->screen.RastPort.BitMap = &s->screen.BitMap;
   memcpy(s->colors, default_colors, sizeof(default_colors));
   memcpy(s->lowcolors, s->colors, sizeof(s->lowcolors)); /* 0xF -> 0xFF */
   s->colormap.Type         = COLORMAP_TYPE_V39;
   s->colormap.Count        = (UWORD)(depth > 5 ? 1 << depth : 32);
   s->colormap.ColorTable   = s->colors;
   s->colormap.LowColorBits = s->lowcolors;
   s->rasinfo.BitMap      = &s->screen.BitMap;
   s->screen.ViewPort.ColorMap = &s->colormap;
   s->screen.ViewPort.RasInfo  = &s->rasinfo;
   s->screen.ViewPort.DWidth   = (WORD)w;
   s->screen.ViewPort.DHeight  = (WORD)h;
   s->screen.ViewPort.Modes    = modes;
   s->xunit = (modes & (HIRES | SUPERHIRES)) ? 1 : 2;
   s->yunit = (modes & LACE) ? 1 : 2;
   /* DrawInfo pens: 2.0 defaults, then SA_Pens (~0-terminated) */
   {
      static const UWORD def2[SHIM_NPENS] = {0, 1, 1, 2, 1, 3, 1, 0, 2, 1, 2, 1};
      static const UWORD def1[SHIM_NPENS] = {0, 1, 1, 1, 0, 1, 0, 0, 1, 1, 0, 1};
      memcpy(s->pens, depth > 1 ? def2 : def1, sizeof(s->pens));
      for(i = 0; pens && i < SHIM_NPENS && pens[i] != (UWORD)~0; i++)
         s->pens[i] = pens[i];
   }
   if(pubname) s->pubname = strdup(pubname);
   s->next_z = SHIM_Z_WINDOW;
   s->next_backdrop_z = SHIM_Z_BACKDROP;

   if(!shim_display_open(s))
   {
      shim_bm_free(&s->screen.BitMap);
      free(s->pubname);
      free(s);
      return(NULL);
   }
   if(s->screen.Flags & SHOWTITLE) draw_screen_bar(s);

   if(behind && shim_screens)
   {
      struct ShimScreen *last = shim_screens;
      while(last->next) last = last->next;
      last->next = s;
   }
   else
   {
      s->next = shim_screens;
      shim_screens = s;
      shim_display_raise(s);
   }
   /* Screen.NextScreen follows the shim's list */
   {
      struct ShimScreen *p;
      for(p = shim_screens; p; p = p->next)
         p->screen.NextScreen = p->next ? &p->next->screen : NULL;
   }
   return(&s->screen);
}

struct Screen *OpenScreen(struct NewScreen *newScreen)
{
   return(open_screen(newScreen, NULL));
}

/* Tags are read as ULONG and data as pointer-sized for the tags whose
 * data is a pointer, ULONG otherwise (see utility/tagitem.h). */
struct Screen *OpenScreenTags(struct NewScreen *newScreen, ULONG tag1Type,
                              ...)
{
   struct TagItem tags[64];
   va_list ap;
   ULONG   tag = tag1Type;
   int     n = 0;

   va_start(ap, tag1Type);
   while(tag != TAG_DONE && n < 63)
   {
      tags[n].ti_Tag = tag;
      switch(tag)
      {
      case SA_Title: case SA_Colors: case SA_Font: case SA_BitMap:
      case SA_PubName: case SA_PubTask: case SA_DClip: case SA_Pens:
      case SA_ErrorCode: case TAG_MORE:
         tags[n].ti_Data = va_arg(ap, uintptr_t);
         break;
      default:
         tags[n].ti_Data = va_arg(ap, ULONG);
         break;
      }
      if(tag == TAG_MORE) { n++; break; }
      n++;
      tag = va_arg(ap, ULONG);
   }
   va_end(ap);
   if(n == 63) fprintf(stderr, "OpenScreenTags: too many tags\n");
   if(!n || tags[n - 1].ti_Tag != TAG_MORE)
   {
      tags[n].ti_Tag  = TAG_DONE;
      tags[n].ti_Data = 0;
   }
   return(open_screen(newScreen, tags));
}

struct Screen *OpenScreenTagList(struct NewScreen *newScreen,
                                 struct TagItem *tagList)
{
   return(open_screen(newScreen, tagList));
}

BOOL CloseScreen(struct Screen *screen)
{
   struct ShimScreen *s = screen_of(screen), **pp, *p;
   if(!s) return(TRUE);
   if(s->screen.FirstWindow) return(FALSE);
   for(pp = &shim_screens; *pp; pp = &(*pp)->next)
      if(*pp == s) { *pp = s->next; break; }
   for(p = shim_screens; p; p = p->next)
      p->screen.NextScreen = p->next ? &p->next->screen : NULL;
   if(s == workbench) workbench = NULL;
   while(s->covers) shim_cover_remove(s, s->covers);
   shim_display_close(s);
   shim_bm_free(&s->screen.BitMap);
   free(s->pubname);
   free(s);
   shim_gfx_dirty = 1;
   return(TRUE);
}

/* The Workbench screen, opened when something needs it (a window of
 * type WBENCHSCREEN, or an AutoRequest() with no window). */
static struct ShimScreen *shim_workbench(void)
{
   struct NewScreen ns;
   if(workbench) return(workbench);
   memset(&ns, 0, sizeof(ns));
   ns.Width = -1; ns.Height = -1; ns.Depth = 2;
   ns.DetailPen = 0; ns.BlockPen = 1;
   ns.ViewModes = HIRES;
   ns.Type = WBENCHSCREEN;
   ns.DefaultTitle = (STRPTR)"Workbench Screen";
   workbench = screen_of(open_screen(&ns, NULL));
   if(workbench) workbench->pubname = strdup("Workbench");
   return(workbench);
}

UWORD PubScreenStatus(struct Screen *screen, ULONG statusFlags)
{
   static UWORD status = 0;
   UWORD old = status;
   (void)screen;
   status = (UWORD)statusFlags;
   return((UWORD)(old & PSNF_PRIVATE));
}

struct Screen *LockPubScreen(CONST_STRPTR name)
{
   struct ShimScreen *s;
   if(!name)
      s = default_pub();
   else if(!strcasecmp((const char *)name, "Workbench"))
      s = shim_workbench();
   else
      s = find_pub((const char *)name);
   return(s ? &s->screen : NULL);
}

void UnlockPubScreen(CONST_STRPTR name, struct Screen *screen)
{
   (void)name; (void)screen;
}

/* nameBuffer gets the default public screen's name ("Workbench" unless
 * set); it must hold MAXPUBSCREENNAME + 1 bytes. */
void GetDefaultPubScreen(STRPTR nameBuffer)
{
   if(!nameBuffer) return;
   strcpy((char *)nameBuffer, default_pubname[0] && find_pub(default_pubname)
                              ? default_pubname : "Workbench");
}

/* NULL makes Workbench the default. The screen need not be open yet:
 * until it is, Workbench is used. */
void SetDefaultPubScreen(STRPTR name)
{
   if(!name || !strcasecmp((const char *)name, "Workbench"))
      default_pubname[0] = '\0';
   else
   {
      strncpy(default_pubname, (const char *)name, MAXPUBSCREENNAME);
      default_pubname[MAXPUBSCREENNAME] = '\0';
   }
}

/* SHANGHAI is honoured by OpenWindow(); POPPUBSCREEN is accepted and
 * ignored. Returns the old modes. Note that programs run with system()
 * are Linux programs and do not open windows on shim screens. */
UWORD SetPubScreenModes(ULONG modes)
{
   UWORD old = pubscreen_modes;
   pubscreen_modes = (UWORD)modes;
   return(old);
}

BOOL GetScreenData(APTR buffer, ULONG size, ULONG type,
                   struct Screen *screen)
{
   struct Screen tmp;
   int w, h;

   if(!buffer) return(FALSE);
   if((type & SCREENTYPE) == CUSTOMSCREEN)
   {
      if(!screen) return(FALSE);
      tmp = *screen;
   }
   else if(workbench)
      tmp = workbench->screen;
   else
   {
      /* Describe the Workbench screen without opening it */
      memset(&tmp, 0, sizeof(tmp));
      wb_size(&w, &h);
      tmp.Width = (WORD)w;
      tmp.Height = (WORD)h;
      tmp.Flags = WBENCHSCREEN | SHOWTITLE;
      tmp.BarHeight = BAR_HEIGHT;
      tmp.WBorTop = 2; tmp.WBorLeft = 4; tmp.WBorRight = 4; tmp.WBorBottom = 2;
      tmp.ViewPort.DWidth = (WORD)w;
      tmp.ViewPort.DHeight = (WORD)h;
      tmp.ViewPort.Modes = HIRES;
      InitBitMap(&tmp.BitMap, 2, w, h);
   }
   memcpy(buffer, &tmp, size < sizeof(tmp) ? size : sizeof(tmp));
   return(TRUE);
}

void ShowTitle(struct Screen *screen, BOOL showIt)
{
   struct ShimScreen *s = screen_of(screen);
   if(!s) return;
   if(showIt)
   {
      s->screen.Flags |= SHOWTITLE;
      draw_screen_bar(s);
   }
   else
      s->screen.Flags &= (UWORD)~SHOWTITLE;
}

static void relink_screen(struct ShimScreen *s, BOOL front)
{
   struct ShimScreen **pp, *p;
   for(pp = &shim_screens; *pp; pp = &(*pp)->next)
      if(*pp == s) { *pp = s->next; break; }
   s->next = NULL;
   if(front) { s->next = shim_screens; shim_screens = s; }
   else
   {
      for(pp = &shim_screens; *pp; pp = &(*pp)->next) ;
      *pp = s;
   }
   for(p = shim_screens; p; p = p->next)
      p->screen.NextScreen = p->next ? &p->next->screen : NULL;
}

void ScreenToBack(struct Screen *screen)
{
   struct ShimScreen *s = screen_of(screen);
   if(!s) return;
   relink_screen(s, FALSE);
   shim_display_lower(s);
   if(shim_screens && shim_screens != s) shim_display_raise(shim_screens);
}

void ScreenToFront(struct Screen *screen)
{
   struct ShimScreen *s = screen_of(screen);
   if(!s) return;
   relink_screen(s, TRUE);
   shim_display_raise(s);
}

LONG RemakeDisplay(void)
{
   shim_display_frame();
   return(0);
}

/* Rebuilding the copper list: nothing to do until MrgCop() shows it. */
LONG MakeScreen(struct Screen *screen)
{
   (void)screen;
   return(0);
}

/* There is no Workbench to move: the host desktop is there. */
/* The Workbench screen (and its host window) in front of or behind the
 * others. CPK puts it in front to show its control window again after a
 * picture. FALSE if it is not open: no window has been opened on it. */
BOOL WBenchToBack(void)
{
   if(!workbench) return(FALSE);
   ScreenToBack(&workbench->screen);
   return(TRUE);
}

BOOL WBenchToFront(void)
{
   if(!workbench) return(FALSE);
   ScreenToFront(&workbench->screen);
   return(TRUE);
}

/* ================================================================ */
/* Windows                                                           */
/* ================================================================ */
static BOOL has_titlebar(struct Window *w)
{
   return(!(w->Flags & BORDERLESS) &&
          (w->Title || (w->Flags & (WINDOWDRAG | WINDOWDEPTH | WINDOWCLOSE))));
}

static void draw_frame(struct ShimWindow *sw)
{
   struct Window     *w  = &sw->window;
   struct ShimScreen *s  = screen_of(w->WScreen);
   struct RastPort   *rp = &sw->rp;
   int x1 = w->Width - 1, y1 = w->Height - 1;
   int shine = shim_pen(s, SHIM_SHINEPEN), shadow = shim_pen(s, SHIM_SHADOWPEN);
   int act = (w->Flags & WINDOWACTIVE) != 0;
   int fill = act ? shim_pen(s, SHIM_FILLPEN) : shim_pen(s, SHIM_BACKGROUNDPEN);
   int i;

   if(w->Flags & BORDERLESS) return;
   /* side and bottom borders */
   for(i = 0; i < w->BorderLeft; i++)
      shim_rp_line(rp, i, 0, i, y1, SHIM_OP_PEN, fill);
   for(i = 0; i < w->BorderRight; i++)
      shim_rp_line(rp, x1 - i, 0, x1 - i, y1, SHIM_OP_PEN, fill);
   for(i = 0; i < w->BorderBottom; i++)
      shim_rp_line(rp, 0, y1 - i, x1, y1 - i, SHIM_OP_PEN, fill);
   for(i = 0; i < w->BorderTop; i++)
      shim_rp_line(rp, 0, i, x1, i, SHIM_OP_PEN, fill);
   shim_rp_line(rp, 0, 0, x1, 0, SHIM_OP_PEN, shine);
   shim_rp_line(rp, 0, 0, 0, y1, SHIM_OP_PEN, shine);
   shim_rp_line(rp, x1, 0, x1, y1, SHIM_OP_PEN, shadow);
   shim_rp_line(rp, 0, y1, x1, y1, SHIM_OP_PEN, shadow);
   /* inner edge */
   shim_rp_line(rp, w->BorderLeft - 1, w->BorderTop - 1,
                x1 - w->BorderRight + 1, w->BorderTop - 1, SHIM_OP_PEN, shadow);
   shim_rp_line(rp, w->BorderLeft - 1, w->BorderTop - 1,
                w->BorderLeft - 1, y1 - w->BorderBottom + 1, SHIM_OP_PEN, shadow);
   shim_rp_line(rp, x1 - w->BorderRight + 1, w->BorderTop - 1,
                x1 - w->BorderRight + 1, y1 - w->BorderBottom + 1,
                SHIM_OP_PEN, shine);
   shim_rp_line(rp, w->BorderLeft - 1, y1 - w->BorderBottom + 1,
                x1 - w->BorderRight + 1, y1 - w->BorderBottom + 1,
                SHIM_OP_PEN, shine);
   if(has_titlebar(w))
   {
      int tx = 4;
      if(w->Flags & WINDOWCLOSE)
      {
         /* close gadget: a small box */
         shim_rp_line(rp, CLOSE_WIDTH - 1, 1, CLOSE_WIDTH - 1,
                      TITLE_HEIGHT - 2, SHIM_OP_PEN, shadow);
         shim_rp_rect(rp, 6, 3, 11, 7, SHIM_OP_PEN, shadow);
         shim_rp_rect(rp, 7, 4, 10, 6, SHIM_OP_PEN, shine);
         tx = CLOSE_WIDTH + 4;
      }
      if(w->Title)
      {
         const char *t = (const char *)w->Title;
         int n = (int)strlen(t), max = (w->Width - tx - 4) / SHIM_FONT_W;
         if(max > 0)
            shim_rp_text(rp, tx, 2, t, n < max ? n : max,
                         act ? shim_pen(s, SHIM_FILLTEXTPEN)
                             : shim_pen(s, SHIM_TEXTPEN), 0, JAM1);
      }
   }
}

static void show_pointer(struct ShimWindow *sw)
{
   struct ShimScreen *s = screen_of(sw->window.WScreen);
   shim_display_pointer(s, sw->ptr_data, sw->ptr_h, sw->ptr_w, sw->ptr_x,
                        sw->ptr_y, sw->ptr_kind);
}

static unsigned long active_count = 0;     /* activations so far      */

static void set_active(struct ShimWindow *sw)
{
   struct ShimWindow *old = active;
   if(sw) sw->active_seq = ++active_count;
   if(old == sw) return;
   active = sw;
   if(old)
   {
      shim_gadget_deactivate(&old->window);
      old->window.Flags &= ~WINDOWACTIVE;
      draw_frame(old);
      shim_idcmp(&old->window, INACTIVEWINDOW, 0, 0, NULL);
   }
   if(sw)
   {
      sw->window.Flags |= WINDOWACTIVE;
      draw_frame(sw);
      show_pointer(sw);
      shim_native_window_activate(sw);
      shim_idcmp(&sw->window, ACTIVEWINDOW, 0, 0, NULL);
   }
}

struct ShimWindow *shim_active_window(void)
{
   return(active);
}

/* A host window was given the focus */
void shim_input_activate(struct ShimWindow *sw)
{
   if(sw && sw != active) set_active(sw);
}

static void window_mouse(struct ShimWindow *sw)
{
   sw->window.MouseX = (WORD)(mouse_x - sw->window.LeftEdge);
   sw->window.MouseY = (WORD)(mouse_y - sw->window.TopEdge);
   sw->window.GZZMouseX = (WORD)(sw->window.MouseX - sw->window.BorderLeft);
   sw->window.GZZMouseY = (WORD)(sw->window.MouseY - sw->window.BorderTop);
}

struct Window *OpenWindow(struct NewWindow *nw)
{
   struct ShimWindow *sw;
   struct ShimScreen *s;
   struct Window     *w;
   int x, y, wd, ht;

   if(!nw) return(NULL);
   switch(nw->Type & SCREENTYPE)
   {
   case CUSTOMSCREEN: s = screen_of(nw->Screen); break;
   case PUBLICSCREEN: s = nw->Screen ? screen_of(nw->Screen)
                                     : default_pub(); break;
   /* SHANGHAI: Workbench windows open on the default public screen */
   default:           s = (pubscreen_modes & SHANGHAI) ? default_pub()
                                                       : shim_workbench();
                      break;
   }
   if(!s) return(NULL);
   if(!(sw = calloc(1, sizeof(*sw)))) return(NULL);
   w = &sw->window;

   /* Keep the window on its screen, as 2.0 does */
   x = nw->LeftEdge; y = nw->TopEdge; wd = nw->Width; ht = nw->Height;
   if(wd > s->screen.Width)  wd = s->screen.Width;
   if(ht > s->screen.Height) ht = s->screen.Height;
   if(wd < 1) wd = 1;
   if(ht < 1) ht = 1;
   if(x + wd > s->screen.Width)  x = s->screen.Width - wd;
   if(y + ht > s->screen.Height) y = s->screen.Height - ht;
   if(x < 0) x = 0;
   if(y < 0) y = 0;

   w->LeftEdge = (WORD)x; w->TopEdge = (WORD)y;
   w->Width = (WORD)wd;   w->Height = (WORD)ht;
   w->MinWidth = nw->MinWidth;   w->MinHeight = nw->MinHeight;
   w->MaxWidth = nw->MaxWidth;   w->MaxHeight = nw->MaxHeight;
   w->Flags = nw->Flags & ~(ULONG)(WINDOWACTIVE | INREQUEST | MENUSTATE);
   w->Title = nw->Title;
   w->WScreen = &s->screen;
   w->RPort = &sw->rp;
   w->BorderRPort = &sw->rp;
   w->FirstGadget = nw->FirstGadget;
   w->IDCMPFlags = nw->IDCMPFlags;
   w->DetailPen = nw->DetailPen == 0xFF ? s->screen.DetailPen : nw->DetailPen;
   w->BlockPen  = nw->BlockPen  == 0xFF ? s->screen.BlockPen  : nw->BlockPen;
   w->CheckMark = nw->CheckMark;
   w->ScreenTitle = s->screen.DefaultTitle;
   if(!(w->Flags & BORDERLESS))
   {
      w->BorderLeft = 4; w->BorderRight = 4; w->BorderBottom = 2;
      w->BorderTop = has_titlebar(w) ? TITLE_HEIGHT : 2;
   }
   w->GZZWidth  = (WORD)(wd - w->BorderLeft - w->BorderRight);
   w->GZZHeight = (WORD)(ht - w->BorderTop - w->BorderBottom);
   if(w->IDCMPFlags && !(w->UserPort = sw->own_port = CreateMsgPort()))
   {
      free(sw);
      return(NULL);
   }

   /* Layer and RastPort */
   if(w->Flags & BACKDROP)
      sw->layer.z = s->next_backdrop_z++;
   else
   {
      sw->layer.z = s->next_z;
      s->next_z += SHIM_Z_STEP;
   }
   sw->layer.screen = s;
   if(next_host && shim_display_host_scale() > 1)
   {
      sw->layer.host   = 1;
      sw->layer.pscale = shim_display_host_scale();
   }
   next_host = 0;
   sw->layer.layer.rp = &sw->rp;
   sw->layer.layer.bounds.MinX = (WORD)x;
   sw->layer.layer.bounds.MinY = (WORD)y;
   sw->layer.layer.bounds.MaxX = (WORD)(x + wd - 1);
   sw->layer.layer.bounds.MaxY = (WORD)(y + ht - 1);
   w->WLayer = &sw->layer.layer;
   InitRastPort(&sw->rp);
   sw->rp.BitMap = &s->screen.BitMap;
   sw->rp.Layer  = &sw->layer.layer;
   SetAPen(&sw->rp, 1);
   SetBPen(&sw->rp, 0);
   if(!(w->Flags & BACKDROP))
      sw->cover = shim_cover_add(s, x, y, wd, ht, sw->layer.z);

   /* Link: in the shim's list, and first in the screen's window list */
   sw->next = shim_windows;
   shim_windows = sw;
   w->NextWindow = s->screen.FirstWindow;
   s->screen.FirstWindow = w;
   window_mouse(sw);

   shim_rp_rect(&sw->rp, 0, 0, wd - 1, ht - 1, SHIM_OP_PEN, 0);
   draw_frame(sw);
   if(w->FirstGadget) RefreshGadgets(w->FirstGadget, w, NULL);
   shim_native_window_open(sw);
   if(nw->Flags & ACTIVATE) set_active(sw);
   return(w);
}

/* OpenWindowTagList(): the NewWindow (or defaults) with the WA_ tags
 * applied, then OpenWindow(). WA_SuperBitMap, WA_Zoom, WA_Colors,
 * WA_BackFill, WA_MouseQueue/RptQueue and WA_MenuHelp are accepted and
 * ignored, as is WA_DepthGadget (no such gadget here); WA_SizeGadget
 * lets a host window be resized (shim_input_size()). */
static void wflag(ULONG *flags, ULONG bit, uintptr_t on)
{
   if(on) *flags |= bit; else *flags &= ~bit;
}

struct Window *OpenWindowTagList(struct NewWindow *newWindow,
                                 struct TagItem *tagList)
{
   struct NewWindow nw;
   struct TagItem  *t, *list = tagList;
   const char      *pubname = NULL;
   struct Screen   *pubscreen = NULL;
   STRPTR           screentitle = NULL;
   int              innerw = -1, innerh = -1, pub = 0, fallback = 0;
   int              host = 0;
   struct Window   *w;

   if(newWindow) nw = *newWindow;
   else
   {
      memset(&nw, 0, sizeof(nw));
      nw.Width = 100; nw.Height = 50;          /* V36 defaults */
      nw.DetailPen = nw.BlockPen = 0xFF;
      nw.MinWidth = nw.MinHeight = 0;
      nw.MaxWidth = nw.MaxHeight = 0xFFFF;
      nw.Type = WBENCHSCREEN;
   }
   while((t = next_tag(&list)) != NULL)
   {
      uintptr_t d = t->ti_Data;
      switch(t->ti_Tag)
      {
      case WA_Left:          nw.LeftEdge = (WORD)d; break;
      case WA_Top:           nw.TopEdge = (WORD)d; break;
      case WA_Width:         nw.Width = (WORD)d; break;
      case WA_Height:        nw.Height = (WORD)d; break;
      case WA_InnerWidth:    innerw = (int)d; break;
      case WA_InnerHeight:   innerh = (int)d; break;
      case WA_DetailPen:     nw.DetailPen = (UBYTE)d; break;
      case WA_BlockPen:      nw.BlockPen = (UBYTE)d; break;
      case WA_IDCMP:         nw.IDCMPFlags = (ULONG)d; break;
      case WA_Flags:         nw.Flags = (ULONG)d; break;
      case WA_Gadgets:       nw.FirstGadget = (struct Gadget *)d; break;
      case WA_Checkmark:     nw.CheckMark = (struct Image *)d; break;
      case WA_Title:         nw.Title = (STRPTR)d; break;
      case WA_ScreenTitle:   screentitle = (STRPTR)d; break;
      case WA_CustomScreen:  nw.Screen = (struct Screen *)d;
                             nw.Type = CUSTOMSCREEN; break;
      case WA_PubScreenName: pubname = (const char *)d; pub = 1; break;
      case WA_PubScreen:     pubscreen = (struct Screen *)d; pub = 2; break;
      case WA_PubScreenFallBack: fallback = d != 0; break;
      case WA_MinWidth:      nw.MinWidth = (WORD)d; break;
      case WA_MinHeight:     nw.MinHeight = (WORD)d; break;
      case WA_MaxWidth:      nw.MaxWidth = (UWORD)d; break;
      case WA_MaxHeight:     nw.MaxHeight = (UWORD)d; break;
      case WA_DragBar:       wflag(&nw.Flags, WINDOWDRAG, d); break;
      case WA_CloseGadget:   wflag(&nw.Flags, WINDOWCLOSE, d); break;
      case WA_SizeGadget:    wflag(&nw.Flags, WINDOWSIZING, d); break;
      case WA_DepthGadget:   wflag(&nw.Flags, WINDOWDEPTH, d); break;
      case WA_Backdrop:      wflag(&nw.Flags, BACKDROP, d); break;
      case WA_ReportMouse:   wflag(&nw.Flags, REPORTMOUSE, d); break;
      case WA_NoCareRefresh: wflag(&nw.Flags, NOCAREREFRESH, d); break;
      case WA_Borderless:    wflag(&nw.Flags, BORDERLESS, d); break;
      case WA_Activate:      wflag(&nw.Flags, ACTIVATE, d); break;
      case WA_RMBTrap:       wflag(&nw.Flags, RMBTRAP, d); break;
      case WA_GimmeZeroZero: wflag(&nw.Flags, GIMMEZEROZERO, d); break;
      case WA_SimpleRefresh: if(d) nw.Flags = (nw.Flags & ~REFRESHBITS) |
                                             SIMPLE_REFRESH; break;
      case WA_SmartRefresh:  if(d) nw.Flags &= ~REFRESHBITS; break;
      case WA_WBenchWindow:  if(d) nw.Type = WBENCHSCREEN; break;
      case WA_HostPixels:    host = d != 0; break;
      default: break;
      }
   }
   if(pub == 1)
   {
      struct Screen *s = LockPubScreen((CONST_STRPTR)pubname);
      if(!s && !fallback) return(NULL);
      if(!s) s = LockPubScreen(NULL);
      if(!s) return(NULL);
      nw.Screen = s;
      nw.Type = PUBLICSCREEN;
   }
   else if(pub == 2)
   {
      nw.Screen = pubscreen;
      nw.Type = PUBLICSCREEN;
   }
   /* Inner size: add the borders the window will get */
   if(innerw >= 0 || innerh >= 0)
   {
      struct Window tmp;
      int bt = 0, bs = 0, bb = 0;
      memset(&tmp, 0, sizeof(tmp));
      tmp.Flags = nw.Flags;
      tmp.Title = nw.Title;
      if(!(nw.Flags & BORDERLESS))
      {
         bs = 4; bb = 2;
         bt = has_titlebar(&tmp) ? TITLE_HEIGHT : 2;
      }
      if(innerw >= 0) nw.Width  = (WORD)(innerw + 2 * bs);
      if(innerh >= 0) nw.Height = (WORD)(innerh + bt + bb);
   }
   next_host = host;
   w = OpenWindow(&nw);
   next_host = 0;
   if(w && screentitle) w->ScreenTitle = screentitle;
   return(w);
}

/* Tags are read as ULONG and data as pointer-sized for the tags whose
 * data is a pointer, ULONG otherwise (see utility/tagitem.h). */
struct Window *OpenWindowTags(struct NewWindow *newWindow, ULONG tag1Type,
                              ...)
{
   struct TagItem tags[64];
   va_list ap;
   ULONG   tag = tag1Type;
   int     n = 0;

   va_start(ap, tag1Type);
   while(tag != TAG_DONE && n < 63)
   {
      tags[n].ti_Tag = tag;
      switch(tag)
      {
      case WA_Gadgets: case WA_Checkmark: case WA_Title: case WA_ScreenTitle:
      case WA_CustomScreen: case WA_SuperBitMap: case WA_PubScreenName:
      case WA_PubScreen: case WA_Colors: case WA_Zoom: case WA_BackFill:
      case TAG_MORE:
         tags[n].ti_Data = va_arg(ap, uintptr_t);
         break;
      default:
         tags[n].ti_Data = va_arg(ap, ULONG);
         break;
      }
      n++;
      if(tag == TAG_MORE) break;
      tag = va_arg(ap, ULONG);
   }
   va_end(ap);
   if(n == 63) fprintf(stderr, "OpenWindowTags: too many tags\n");
   if(!n || tags[n - 1].ti_Tag != TAG_MORE)
   {
      tags[n].ti_Tag  = TAG_DONE;
      tags[n].ti_Data = 0;
   }
   return(OpenWindowTagList(newWindow, tags));
}

void CloseWindow(struct Window *w)
{
   struct ShimWindow *sw = shim_window_of(w), **pp;
   struct ShimScreen *s;
   struct Window    **wp;
   struct Gadget     *g;
   int                reactivate = 0;

   if(!w) return;
   s = screen_of(w->WScreen);
   shim_native_window_close(sw);
   shim_menu_cancel_window(w);
   shim_gadget_deactivate(w);
   for(g = w->FirstGadget; g; g = g->NextGadget) shim_gadget_forget(g);
   while(w->FirstRequest)
   {
      struct ShimReq *r = shim_req_of(w->FirstRequest);
      struct Requester *req = w->FirstRequest;
      w->FirstRequest = req->OlderRequest;
      for(g = req->ReqGadget; g; g = g->NextGadget) shim_gadget_forget(g);
      if(r)
      {
         struct ShimReq **rp;
         shim_cover_remove(s, r->cover);
         for(rp = &requests; *rp; rp = &(*rp)->next)
            if(*rp == r) { *rp = r->next; break; }
         free(r);
      }
      req->ReqLayer = NULL;
      req->Flags &= (UWORD)~REQACTIVE;
   }
   if(drag == sw) drag = NULL;
   if(active == sw)
   {
      active     = NULL;
      reactivate = 1;
   }
   if(w->UserPort && w->UserPort == sw->own_port)
      flush_port(w->UserPort);
   else if(w->UserPort)
   {
      /* A port the program lent the window (shared between windows):
         take back only this window's messages, as CloseWindowSafely()
         does, and leave the port alone. */
      struct Node *n, *next;
      Forbid();
      for(n = w->UserPort->mp_MsgList.lh_Head; (next = n->ln_Succ) != NULL;
          n = next)
         if(((struct IntuiMessage *)n)->IDCMPWindow == w)
         {
            Remove(n);
            free(n);
         }
      Permit();
   }
   if(sw->own_port) DeleteMsgPort(sw->own_port);
   if(sw->cover) shim_cover_remove(s, sw->cover);
   for(pp = &shim_windows; *pp; pp = &(*pp)->next)
      if(*pp == sw) { *pp = sw->next; break; }
   for(wp = &s->screen.FirstWindow; *wp; wp = &(*wp)->NextWindow)
      if(*wp == w) { *wp = w->NextWindow; break; }
   /* Give the focus back to the open window that had it most recently */
   if(reactivate)
   {
      struct ShimWindow *p, *best = NULL;
      for(p = shim_windows; p; p = p->next)
         if(p->active_seq && (!best || p->active_seq > best->active_seq))
            best = p;
      if(best) set_active(best);
   }
   if(!active) shim_display_pointer(s, NULL, 0, 0, 0, 0, 0);
   free(sw);
   shim_gfx_dirty = 1;
}

BOOL ModifyIDCMP(struct Window *window, ULONG flags)
{
   struct ShimWindow *sw = shim_window_of(window);
   if(!window) return(FALSE);
   if(flags && !window->UserPort)
   {
      if(!sw->own_port && !(sw->own_port = CreateMsgPort())) return(FALSE);
      window->UserPort = sw->own_port;
   }
   window->IDCMPFlags = flags;
   if(!flags && window->UserPort && window->UserPort == sw->own_port)
   {
      flush_port(sw->own_port);
      DeleteMsgPort(sw->own_port);
      sw->own_port = NULL;
      window->UserPort = NULL;
   }
   return(TRUE);
}

void ActivateWindow(struct Window *window)
{
   if(window) set_active(shim_window_of(window));
}

void SetPointer(struct Window *window, UWORD *pointer, LONG height,
                LONG width, LONG xOffset, LONG yOffset)
{
   struct ShimWindow *sw = shim_window_of(window);
   if(!sw) return;
   sw->ptr_kind = 0;
   sw->ptr_data = pointer;
   sw->ptr_h = (int)height; sw->ptr_w = (int)width;
   sw->ptr_x = (int)xOffset; sw->ptr_y = (int)yOffset;
   window->Pointer   = pointer;
   window->PtrHeight = (BYTE)height;
   window->PtrWidth  = (BYTE)width;
   window->XOffset   = (BYTE)xOffset;
   window->YOffset   = (BYTE)yOffset;
   if(sw == active) show_pointer(sw);
}

void ClearPointer(struct Window *window)
{
   SetPointer(window, NULL, 0, 0, 0, 0);
}

/* SetHostPointer() (amiga_host.h) */
void SetHostPointer(struct Window *window, LONG kind)
{
   struct ShimWindow *sw = shim_window_of(window);
   if(!sw) return;
   SetPointer(window, NULL, 0, 0, 0, 0);
   sw->ptr_kind = (int)kind;
   if(sw == active) show_pointer(sw);
}

/* Move a window, carrying its contents (drag bar). */
static void move_window(struct ShimWindow *sw, int nx, int ny)
{
   struct Window     *w = &sw->window;
   struct ShimScreen *s = screen_of(w->WScreen);
   struct BitMap      tmp;
   int i, j, z = sw->layer.z;

   if(nx + w->Width > s->screen.Width)   nx = s->screen.Width - w->Width;
   if(ny + w->Height > s->screen.Height) ny = s->screen.Height - w->Height;
   if(nx < 0) nx = 0;
   if(ny < 0) ny = 0;
   if((nx == w->LeftEdge && ny == w->TopEdge) || !sw->cover || w->FirstRequest)
      return;
   if(!shim_screen_save(s, z, w->LeftEdge, w->TopEdge, &tmp, w->Width,
                        w->Height))
      return;
   shim_cover_remove(s, sw->cover);
   w->LeftEdge = (WORD)nx;
   w->TopEdge  = (WORD)ny;
   sw->layer.layer.bounds.MinX = (WORD)nx;
   sw->layer.layer.bounds.MinY = (WORD)ny;
   sw->layer.layer.bounds.MaxX = (WORD)(nx + w->Width - 1);
   sw->layer.layer.bounds.MaxY = (WORD)(ny + w->Height - 1);
   sw->cover = shim_cover_add(s, nx, ny, w->Width, w->Height, z);
   shim_screen_restore(s, z, nx, ny, &tmp);
   shim_bm_free(&tmp);
   window_mouse(sw);
}

/* Give a window a new size and place, carrying the contents both have
 * (the rest is cleared and the border drawn again), as move_window()
 * does: then NEWSIZE. Kept on the screen, at least 1 x 1 and big enough
 * for its borders. Not for backdrop windows, nor while a requester is
 * up. */
static void change_box(struct ShimWindow *sw, int nx, int ny, int nw,
                       int nh)
{
   struct Window     *w = &sw->window;
   struct ShimScreen *s = screen_of(w->WScreen);
   struct BitMap      tmp;
   int z = sw->layer.z, ow = w->Width, oh = w->Height, kw, kh;
   int minw = w->BorderLeft + w->BorderRight + 1;
   int minh = w->BorderTop + w->BorderBottom + 1;

   if(!s || !sw->cover || w->FirstRequest) return;
   if(nw > s->screen.Width)  nw = s->screen.Width;
   if(nh > s->screen.Height) nh = s->screen.Height;
   if(nw < minw) nw = minw;
   if(nh < minh) nh = minh;
   if(nx + nw > s->screen.Width)  nx = s->screen.Width - nw;
   if(ny + nh > s->screen.Height) ny = s->screen.Height - nh;
   if(nx < 0) nx = 0;
   if(ny < 0) ny = 0;
   if(nx == w->LeftEdge && ny == w->TopEdge && nw == ow && nh == oh)
      return;
   /* the old inside that is still inside, without the old border's
      right and bottom edges */
   kw = (ow - w->BorderRight < nw - w->BorderRight ? ow - w->BorderRight
                                                   : nw - w->BorderRight);
   kh = (oh - w->BorderBottom < nh - w->BorderBottom ? oh - w->BorderBottom
                                                     : nh - w->BorderBottom);
   if(kw < 1) kw = 1;
   if(kh < 1) kh = 1;
   if(!shim_screen_save(s, z, w->LeftEdge, w->TopEdge, &tmp, kw, kh))
      return;
   shim_cover_remove(s, sw->cover);
   w->LeftEdge  = (WORD)nx;
   w->TopEdge   = (WORD)ny;
   w->Width     = (WORD)nw;
   w->Height    = (WORD)nh;
   w->GZZWidth  = (WORD)(nw - w->BorderLeft - w->BorderRight);
   w->GZZHeight = (WORD)(nh - w->BorderTop - w->BorderBottom);
   sw->layer.layer.bounds.MinX = (WORD)nx;
   sw->layer.layer.bounds.MinY = (WORD)ny;
   sw->layer.layer.bounds.MaxX = (WORD)(nx + nw - 1);
   sw->layer.layer.bounds.MaxY = (WORD)(ny + nh - 1);
   sw->cover = shim_cover_add(s, nx, ny, nw, nh, z);
   shim_rp_rect(&sw->rp, 0, 0, nw - 1, nh - 1, SHIM_OP_PEN, 0);
   shim_screen_restore(s, z, nx, ny, &tmp);
   shim_bm_free(&tmp);
   draw_frame(sw);
   if(w->FirstGadget) RefreshGadgets(w->FirstGadget, w, NULL);
   if(nw != ow || nh != oh) shim_console_window_size(w);
   window_mouse(sw);
   shim_gfx_dirty = 1;
   shim_native_window_size(sw);
   shim_idcmp(w, NEWSIZE, 0, 0, NULL);
}

void SizeWindow(struct Window *window, LONG dx, LONG dy)
{
   struct ShimWindow *sw = window ? shim_window_of(window) : NULL;
   if(sw) change_box(sw, window->LeftEdge, window->TopEdge,
                     window->Width + (int)dx, window->Height + (int)dy);
}

void ChangeWindowBox(struct Window *window, LONG left, LONG top,
                     LONG width, LONG height)
{
   struct ShimWindow *sw = window ? shim_window_of(window) : NULL;
   if(sw) change_box(sw, (int)left, (int)top, (int)width, (int)height);
}

/* As on the Amiga: 0 leaves a limit as it is; FALSE (with the others
 * set) if the window's present size is outside the new limits */
BOOL WindowLimits(struct Window *window, LONG widthMin, LONG heightMin,
                  ULONG widthMax, ULONG heightMax)
{
   BOOL ok = TRUE;
   if(!window) return(FALSE);
   if(widthMin)  window->MinWidth  = (WORD)widthMin;
   if(heightMin) window->MinHeight = (WORD)heightMin;
   if(widthMax)  window->MaxWidth  = (UWORD)widthMax;
   if(heightMax) window->MaxHeight = (UWORD)heightMax;
   if(window->Width < window->MinWidth || window->Height < window->MinHeight ||
      (UWORD)window->Width > window->MaxWidth ||
      (UWORD)window->Height > window->MaxHeight)
      ok = FALSE;
   return(ok);
}

/* The user's resize: within the window's limits, as its sizing gadget
 * would be on the Amiga (a limit of 0 is the window's present size) */
void shim_input_size(struct ShimWindow *sw, int width, int height)
{
   struct Window *w = sw ? &sw->window : NULL;
   int minw, minh, maxw, maxh;
   if(!w || !(w->Flags & WINDOWSIZING)) return;
   minw = w->MinWidth  ? w->MinWidth  : w->Width;
   minh = w->MinHeight ? w->MinHeight : w->Height;
   maxw = w->MaxWidth  ? w->MaxWidth  : w->Width;
   maxh = w->MaxHeight ? w->MaxHeight : w->Height;
   if(width  > maxw) width  = maxw;
   if(height > maxh) height = maxh;
   /* where it is: no wider or taller than the screen leaves room for;
      a host window (native windows) has its own place on the desktop,
      so it may be as large as the screen, the Amiga window moving left
      or up in the screen to have the room (change_box()) */
   if(shim_native())
   {
      if(width  > w->WScreen->Width)  width  = w->WScreen->Width;
      if(height > w->WScreen->Height) height = w->WScreen->Height;
   }
   else
   {
      if(width  > w->WScreen->Width  - w->LeftEdge)
         width  = w->WScreen->Width  - w->LeftEdge;
      if(height > w->WScreen->Height - w->TopEdge)
         height = w->WScreen->Height - w->TopEdge;
   }
   if(width  < minw) width  = minw;
   if(height < minh) height = minh;
   change_box(sw, w->LeftEdge, w->TopEdge, width, height);
}

/* Give a window a new stacking position, carrying its contents, as
 * move_window() does for a new place: take its picture, remove its
 * cover (which puts back what is under it), add a cover at the new
 * depth (which saves what is under it there) and draw the picture back
 * as seen from that depth, so windows in front still hide it. Not for
 * backdrop windows, nor while a requester is up (it lives just in front
 * of its window: shim_intuition.c Request()). */
static void restack_window(struct ShimWindow *sw, int nz)
{
   struct Window     *w = &sw->window;
   struct ShimScreen *s = screen_of(w->WScreen);
   struct BitMap      tmp;
   int i, j, x = w->LeftEdge, y = w->TopEdge, z = sw->layer.z;

   if(!s || !sw->cover || w->FirstRequest || nz == z) return;
   if(!shim_screen_save(s, z, x, y, &tmp, w->Width, w->Height)) return;
   shim_cover_remove(s, sw->cover);
   sw->layer.z = nz;
   sw->cover = shim_cover_add(s, x, y, w->Width, w->Height, nz);
   shim_screen_restore(s, nz, x, y, &tmp);
   shim_bm_free(&tmp);
   window_mouse(sw);
   shim_gfx_dirty = 1;
}

void WindowToFront(struct Window *window)
{
   struct ShimWindow *sw = window ? shim_window_of(window) : NULL;
   struct ShimScreen *s;
   struct ShimWindow *o;

   if(!sw || !sw->cover) return;
   s = screen_of(window->WScreen);
   /* Already in front of every other window? */
   for(o = shim_windows; o; o = o->next)
      if(o != sw && o->cover && screen_of(o->window.WScreen) == s &&
         o->layer.z > sw->layer.z) break;
   if(!o) return;
   restack_window(sw, s->next_z);
   s->next_z += SHIM_Z_STEP;
}

/* Behind every other window (backdrop windows excepted). Positions go
 * down from SHIM_Z_WINDOW, SHIM_Z_STEP at a time; should they ever
 * reach the backdrop windows' range, the window stays where it is. */
void WindowToBack(struct Window *window)
{
   struct ShimWindow *sw = window ? shim_window_of(window) : NULL;
   struct ShimScreen *s;
   struct ShimWindow *o;
   int lowest = 0, found = 0;

   if(!sw || !sw->cover) return;
   s = screen_of(window->WScreen);
   for(o = shim_windows; o; o = o->next)
      if(o != sw && o->cover && screen_of(o->window.WScreen) == s &&
         (!found || o->layer.z < lowest))
      {
         lowest = o->layer.z;
         found  = 1;
      }
   if(!found || lowest > sw->layer.z) return;   /* already at the back */
   if(lowest - SHIM_Z_STEP <= s->next_backdrop_z) return;
   restack_window(sw, lowest - SHIM_Z_STEP);
}

/* ================================================================ */
/* Requesters                                                        */
/* ================================================================ */
struct ShimReq *shim_req_of(struct Requester *req)
{
   struct ShimReq *r;
   for(r = requests; r; r = r->next)
      if(r->req == req) return(r);
   return(NULL);
}

void InitRequester(struct Requester *requester)
{
   if(requester) memset(requester, 0, sizeof(*requester));
}

BOOL Request(struct Requester *req, struct Window *w)
{
   struct ShimWindow *sw = shim_window_of(w);
   struct ShimScreen *s;
   struct ShimReq    *r;
   int x, y;

   if(!req || !w || shim_req_of(req)) return(FALSE);
   s = screen_of(w->WScreen);
   if(!(r = calloc(1, sizeof(*r)))) return(FALSE);
   if(req->Flags & POINTREL)
   {
      x = w->MouseX + req->RelLeft;
      y = w->MouseY + req->RelTop;
   }
   else
   {
      x = req->LeftEdge;
      y = req->TopEdge;
   }
   /* Inside the window, clear of its borders */
   if(x + req->Width > w->Width - w->BorderRight)
      x = w->Width - w->BorderRight - req->Width;
   if(y + req->Height > w->Height - w->BorderBottom)
      y = w->Height - w->BorderBottom - req->Height;
   if(x < w->BorderLeft) x = w->BorderLeft;
   if(y < w->BorderTop)  y = w->BorderTop;
   req->LeftEdge = (WORD)x;
   req->TopEdge  = (WORD)y;

   r->req = req;
   r->window = w;
   r->layer.screen = s;
   r->layer.z = sw->layer.z + 1 + w->ReqCount;
   r->layer.layer.rp = &r->rp;
   r->layer.layer.bounds.MinX = (WORD)(w->LeftEdge + x);
   r->layer.layer.bounds.MinY = (WORD)(w->TopEdge + y);
   r->layer.layer.bounds.MaxX = (WORD)(w->LeftEdge + x + req->Width - 1);
   r->layer.layer.bounds.MaxY = (WORD)(w->TopEdge + y + req->Height - 1);
   InitRastPort(&r->rp);
   r->rp.BitMap = &s->screen.BitMap;
   r->rp.Layer  = &r->layer.layer;
   r->cover = shim_cover_add(s, w->LeftEdge + x, w->TopEdge + y, req->Width,
                             req->Height, r->layer.z);
   r->next = requests;
   requests = r;

   req->ReqLayer = &r->layer.layer;
   req->RWindow  = w;
   req->OlderRequest = w->FirstRequest;
   req->Flags |= REQACTIVE;
   w->FirstRequest = req;
   w->ReqCount++;
   w->Flags |= INREQUEST;
   if(active == sw) shim_gadget_deactivate(w);

   if((req->Flags & PREDRAWN) && req->ImageBMap)
      BltBitMap(req->ImageBMap, 0, 0, &s->screen.BitMap, w->LeftEdge + x,
                w->TopEdge + y, req->Width, req->Height, 0xC0, 0xFF, NULL);
   else
   {
      shim_rp_rect(&r->rp, 0, 0, req->Width - 1, req->Height - 1,
                   SHIM_OP_PEN, req->BackFill);
      if(req->ReqBorder) DrawBorder(&r->rp, req->ReqBorder, 0, 0);
      if(req->ReqText)   PrintIText(&r->rp, req->ReqText, 0, 0);
   }
   if(req->ReqGadget) RefreshGadgets(req->ReqGadget, w, req);
   shim_native_window_state(w);
   shim_idcmp(w, REQSET, 0, 0, req);
   return(TRUE);
}

void shim_end_request(struct Requester *req, struct Window *w)
{
   struct ShimReq *r = shim_req_of(req), **rp;
   struct Requester **pp;
   struct Gadget *g;

   if(!r || !w) return;
   w = r->window;
   for(g = req->ReqGadget; g; g = g->NextGadget) shim_gadget_forget(g);
   for(pp = &w->FirstRequest; *pp; pp = &(*pp)->OlderRequest)
      if(*pp == req) { *pp = req->OlderRequest; break; }
   shim_cover_remove(screen_of(w->WScreen), r->cover);
   for(rp = &requests; *rp; rp = &(*rp)->next)
      if(*rp == r) { *rp = r->next; break; }
   free(r);
   req->ReqLayer = NULL;
   req->Flags &= (UWORD)~REQACTIVE;
   if(w->ReqCount > 0) w->ReqCount--;
   if(!w->FirstRequest) w->Flags &= ~INREQUEST;
   shim_native_window_state(w);
   shim_idcmp(w, REQCLEAR, 0, 0, req);
}

void EndRequest(struct Requester *requester, struct Window *window)
{
   shim_end_request(requester, window);
}

/* ================================================================ */
/* Text, borders                                                     */
/* ================================================================ */
/* Like Intuition, this leaves the RastPort's pens and draw mode alone
 * but its pen position just after the last text drawn (as Move() and
 * Text() would): routines/GetAFile/getfile.c relies on rp->cp_x. */
void PrintIText(struct RastPort *rp, struct IntuiText *t, LONG left, LONG top)
{
   for(; rp && t; t = t->NextText)
   {
      const char *s = (const char *)t->IText;
      int x = (int)left + t->LeftEdge, y = (int)top + t->TopEdge, n;
      if(!s) continue;
      n = (int)strlen(s);
      shim_rp_text(rp, x, y, s, n, t->FrontPen, t->BackPen, t->DrawMode);
      rp->cp_x = (WORD)(x + n * SHIM_FONT_W);
      rp->cp_y = (WORD)(y + SHIM_FONT_BASELINE);
   }
}

/* Width in pixels of the first IntuiText (its font is always 8 wide) */
LONG IntuiTextLength(struct IntuiText *iText)
{
   if(!iText || !iText->IText) return(0);
   return((LONG)strlen((const char *)iText->IText) * SHIM_FONT_W);
}

void DrawBorder(struct RastPort *rp, struct Border *b, LONG left, LONG top)
{
   for(; rp && b; b = b->NextBorder)
   {
      int op = (b->DrawMode & COMPLEMENT) ? SHIM_OP_XOR : SHIM_OP_PEN;
      int ox = (int)left + b->LeftEdge, oy = (int)top + b->TopEdge, i;
      if(!b->XY || b->Count <= 0) continue;
      if(b->Count == 1)
         shim_rp_pixel(rp, ox + b->XY[0], oy + b->XY[1], op, b->FrontPen);
      for(i = 1; i < b->Count; i++)
         shim_rp_line(rp, ox + b->XY[2 * i - 2], oy + b->XY[2 * i - 1],
                      ox + b->XY[2 * i], oy + b->XY[2 * i + 1], op,
                      b->FrontPen);
   }
}

/* ================================================================ */
/* AutoRequest                                                       */
/* ================================================================ */
static int text_extent(struct IntuiText *t, int *height)
{
   int w = 0, h = 0;
   for(; t; t = t->NextText)
   {
      int r = t->LeftEdge + (t->IText ? (int)strlen((char *)t->IText) : 0) *
              SHIM_FONT_W;
      int b = t->TopEdge + SHIM_FONT_H;
      if(r > w) w = r;
      if(b > h) h = b;
   }
   if(height) *height = h;
   return(w);
}

struct AutoGad {
   struct Gadget g;
   struct Border b;
   WORD          xy[10];
};

static void auto_gadget(struct AutoGad *a, struct IntuiText *text, int id)
{
   int th, tw = text_extent(text, &th);
   int w = tw + 2 * 6, h = th + 2 * 3;
   memset(a, 0, sizeof(*a));
   a->xy[0] = 0;          a->xy[1] = 0;
   a->xy[2] = (WORD)(w - 1); a->xy[3] = 0;
   a->xy[4] = (WORD)(w - 1); a->xy[5] = (WORD)(h - 1);
   a->xy[6] = 0;          a->xy[7] = (WORD)(h - 1);
   a->xy[8] = 0;          a->xy[9] = 0;
   a->b.FrontPen = 1;                    /* set to TEXTPEN by the caller */
   a->b.DrawMode = JAM1;
   a->b.Count = 5;
   a->b.XY = a->xy;
   a->g.Width = (WORD)w;
   a->g.Height = (WORD)h;
   a->g.Flags = GADGHCOMP;
   a->g.Activation = RELVERIFY;
   a->g.GadgetType = BOOLGADGET;
   a->g.GadgetRender = &a->b;
   a->g.UserData = text;            /* drawn by AutoRequest(), see below */
   a->g.GadgetID = (UWORD)id;
}

/* IntuiTexts in one pen, JAM1 (the program's own pens are ignored) */
static void itext_pen(struct RastPort *rp, struct IntuiText *t, int x, int y,
                      int pen)
{
   for(; t; t = t->NextText)
      if(t->IText)
         shim_rp_text(rp, x + t->LeftEdge, y + t->TopEdge,
                      (const char *)t->IText, (int)strlen((char *)t->IText),
                      pen, 0, JAM1);
}

static void auto_stderr(struct IntuiText *body, struct IntuiText *pos,
                        struct IntuiText *neg)
{
   struct IntuiText *t;
   fprintf(stderr, "System request:\n");
   for(t = body; t; t = t->NextText)
      if(t->IText) fprintf(stderr, "  | %s\n", (char *)t->IText);
   fprintf(stderr, "  [%s]%s%s%s -> %s\n",
           pos && pos->IText ? (char *)pos->IText : "",
           neg && neg->IText ? " [" : "",
           neg && neg->IText ? (char *)neg->IText : "",
           neg && neg->IText ? "]" : "",
           neg ? (neg->IText ? (char *)neg->IText : "negative") : "positive");
}

BOOL AutoRequest(struct Window *window, struct IntuiText *body,
                 struct IntuiText *posText, struct IntuiText *negText,
                 ULONG pFlag, ULONG nFlag, ULONG width, ULONG height)
{
   struct ShimScreen *s = window ? screen_of(window->WScreen) : NULL;
   struct ShimWindow *was_active = active;
   struct AutoGad     pos, neg;
   struct NewWindow   nw;
   struct Window     *w;
   int  bw, bh, rowh, ww, wh, result = -1;
   BOOL temp_wb = FALSE;

   (void)pFlag; (void)nFlag; (void)width; (void)height;
   if(shim_native())
   {
      /* a desktop message box: the body's lines in order */
      char  text[2048];
      struct IntuiText *t, *lines[64];
      int   n = 0, i, j;
      BOOL  r;
      size_t len = 0;
      for(t = body; t && n < 64; t = t->NextText)
         if(t->IText) lines[n++] = t;
      for(i = 1; i < n; i++)
         for(j = i; j > 0 && lines[j - 1]->TopEdge > lines[j]->TopEdge; j--)
         {
            t = lines[j]; lines[j] = lines[j - 1]; lines[j - 1] = t;
         }
      text[0] = 0;
      for(i = 0; i < n; i++)
         len += (size_t)snprintf(text + len, len < sizeof(text)
                                             ? sizeof(text) - len : 0,
                                 "%s%s", i ? "\n" : "",
                                 (const char *)lines[i]->IText);
      if(shim_native_auto_request(window, text,
                                  posText && posText->IText
                                  ? (const char *)posText->IText : NULL,
                                  negText && negText->IText
                                  ? (const char *)negText->IText : NULL, &r))
         return(r);
   }
   if(!s) s = shim_front_screen();
   if(!s)
   {
      temp_wb = workbench == NULL;
      s = shim_workbench();
   }
   if(!s)
   {
      auto_stderr(body, posText, negText);
      return(negText ? FALSE : TRUE);
   }
   bw = text_extent(body, &bh);
   if(posText) auto_gadget(&pos, posText, 1);
   if(negText) auto_gadget(&neg, negText, 0);
   pos.b.FrontPen = neg.b.FrontPen = (UBYTE)shim_pen(s, SHIM_TEXTPEN);
   rowh = posText ? pos.g.Height : negText ? neg.g.Height : 0;
   if(negText && neg.g.Height > rowh) rowh = neg.g.Height;
   ww = bw + 2 * 12 + 8;
   if((posText ? pos.g.Width : 0) + (negText ? neg.g.Width : 0) + 40 > ww)
      ww = (posText ? pos.g.Width : 0) + (negText ? neg.g.Width : 0) + 40;
   wh = TITLE_HEIGHT + 6 + bh + 8 + rowh + 6;
   if(ww > s->screen.Width)  ww = s->screen.Width;
   if(wh > s->screen.Height) wh = s->screen.Height;

   memset(&nw, 0, sizeof(nw));
   nw.LeftEdge = (WORD)((s->screen.Width - ww) / 2);
   nw.TopEdge  = (WORD)((s->screen.Height - wh) / 2);
   nw.Width = (WORD)ww; nw.Height = (WORD)wh;
   nw.DetailPen = 0xFF; nw.BlockPen = 0xFF;
   nw.IDCMPFlags = GADGETUP | RAWKEY;
   nw.Flags = WINDOWDRAG | ACTIVATE | SMART_REFRESH | NOCAREREFRESH;
   nw.Title = (STRPTR)"System Request";
   nw.Screen = &s->screen;
   nw.Type = CUSTOMSCREEN;
   if(posText)
   {
      pos.g.LeftEdge = 4 + 6;
      pos.g.TopEdge  = (WORD)(wh - 2 - 4 - pos.g.Height);
      nw.FirstGadget = &pos.g;
   }
   if(negText)
   {
      neg.g.LeftEdge = (WORD)(ww - 4 - 6 - neg.g.Width);
      neg.g.TopEdge  = (WORD)(wh - 2 - 4 - neg.g.Height);
      if(posText) pos.g.NextGadget = &neg.g;
      else        nw.FirstGadget = &neg.g;
   }
   if(!(w = OpenWindow(&nw)))
   {
      auto_stderr(body, posText, negText);
      if(temp_wb) CloseScreen(&s->screen);
      return(negText ? FALSE : TRUE);
   }
   itext_pen(w->RPort, body, w->BorderLeft + 12, w->BorderTop + 6,
             shim_pen(s, SHIM_TEXTPEN));
   if(posText) itext_pen(w->RPort, posText, pos.g.LeftEdge, pos.g.TopEdge,
                         shim_pen(s, SHIM_TEXTPEN));
   if(negText) itext_pen(w->RPort, negText, neg.g.LeftEdge, neg.g.TopEdge,
                         shim_pen(s, SHIM_TEXTPEN));

   while(result < 0)
   {
      struct IntuiMessage *m;
      Wait(1UL << w->UserPort->mp_SigBit);
      while((m = (struct IntuiMessage *)GetMsg(w->UserPort)) != NULL)
      {
         if(m->Class == GADGETUP && result < 0)
            result = ((struct Gadget *)m->IAddress)->GadgetID;
         else if(m->Class == RAWKEY && !(m->Code & IECODE_UP_PREFIX))
         {
            BOOL amiga = (m->Qualifier & (IEQUALIFIER_LCOMMAND |
                                          IEQUALIFIER_RCOMMAND)) != 0;
            if((amiga && m->Code == 0x34) || m->Code == 0x44)   /* V/Return */
               result = posText ? 1 : 0;
            else if((amiga && m->Code == 0x35) || m->Code == 0x45)  /* B/Esc */
               result = negText ? 0 : 1;
         }
         ReplyMsg(&m->ExecMessage);
      }
   }
   CloseWindow(w);
   if(was_active && was_active != shim_window_of(w))
   {
      struct ShimWindow *p;
      for(p = shim_windows; p; p = p->next)
         if(p == was_active) { set_active(p); break; }
   }
   if(temp_wb) CloseScreen(&s->screen);
   return(result ? TRUE : FALSE);
}

/* ================================================================ */
/* Remember                                                          */
/* ================================================================ */
APTR AllocRemember(struct Remember **key, ULONG size, ULONG flags)
{
   struct Remember *r;
   if(!key || !(r = calloc(1, sizeof(*r)))) return(NULL);
   if(!(r->Memory = AllocMem(size, flags)))
   {
      free(r);
      return(NULL);
   }
   r->RememberSize = size;
   r->NextRemember = *key;
   *key = r;
   return(r->Memory);
}

void FreeRemember(struct Remember **key, BOOL reallyForget)
{
   struct Remember *r, *next;
   if(!key) return;
   for(r = *key; r; r = next)
   {
      next = r->NextRemember;
      if(reallyForget) FreeMem(r->Memory, r->RememberSize);
      free(r);
   }
   *key = NULL;
}

/* ================================================================ */
/* Input from the display                                            */
/* ================================================================ */
/* The host window the next input event came from (native windows) */
static struct ShimWindow *input_target = NULL;

void shim_input_target(struct ShimWindow *sw)
{
   input_target = sw;
}

/* The window under a screen position, front-most first */
static struct ShimWindow *window_at(struct ShimScreen *s, int x, int y)
{
   struct ShimWindow *sw, *best = NULL;
   if(input_target)
   {
      for(sw = shim_windows; sw; sw = sw->next)
         if(sw == input_target) return(sw);
      input_target = NULL;
   }
   for(sw = shim_windows; sw; sw = sw->next)
   {
      struct Window *w = &sw->window;
      if(screen_of(w->WScreen) != s) continue;
      if(x < w->LeftEdge || y < w->TopEdge || x >= w->LeftEdge + w->Width ||
         y >= w->TopEdge + w->Height) continue;
      if(!best || sw->layer.z > best->layer.z) best = sw;
   }
   return(best);
}

static void all_window_mouse(void)
{
   struct ShimWindow *sw;
   for(sw = shim_windows; sw; sw = sw->next) window_mouse(sw);
}

void shim_input_mouse(struct ShimScreen *s, int x, int y, UWORD qual)
{
   if(s != shim_front_screen()) return;
   mouse_x = x; mouse_y = y;
   s->screen.MouseX = (WORD)x;
   s->screen.MouseY = (WORD)y;
   all_window_mouse();
   if(shim_menu_active())        { shim_menu_move(x, y); return; }
   if(drag) { move_window(drag, x - drag_dx, y - drag_dy); return; }
   if(shim_console_dragging())   { shim_console_drag(x, y); return; }
   if(shim_gadget_tracking())    { shim_gadget_move(x, y, qual); return; }
   if(active && (active->window.Flags & REPORTMOUSE))
      shim_idcmp(&active->window, MOUSEMOVE, 0, qual, NULL);
}

void shim_input_button(struct ShimScreen *s, int button, BOOL down, int x,
                       int y, UWORD qual)
{
   struct ShimWindow *sw;
   struct Window     *w;

   if(s != shim_front_screen()) return;
   shim_input_mouse(s, x, y, qual);
   if(button == SHIM_RBUTTON)
   {
      if(shim_menu_active())
      {
         if(!down) shim_menu_end(x, y, qual);
         return;
      }
      if(!active) return;
      w = &active->window;
      if(down && !shim_native() && w->MenuStrip && !(w->Flags & RMBTRAP) &&
         !w->FirstRequest &&
         !shim_gadget_tracking() && !drag)
      {
         shim_menu_start(s, w, x, y);
         return;
      }
      if(w->Flags & RMBTRAP)
         shim_idcmp(w, MOUSEBUTTONS, down ? MENUDOWN : MENUUP, qual, NULL);
      return;
   }

   /* Left button */
   if(!down)
   {
      int taken = press_taken;
      press_taken = 0;
      if(shim_menu_active()) return;
      if(drag) { drag = NULL; return; }
      if(shim_console_dragging()) { shim_console_release(); return; }
      if(shim_gadget_tracking()) { shim_gadget_release(x, y, qual); return; }
      if(active && !taken)
         shim_idcmp(&active->window, MOUSEBUTTONS, SELECTUP, qual, NULL);
      return;
   }
   press_taken = 1;
   if(shim_menu_active()) return;      /* multi-select: not supported */
   if(!(sw = window_at(s, x, y))) return;
   w = &sw->window;
   set_active(sw);
   x -= w->LeftEdge;
   y -= w->TopEdge;
   if(w->FirstRequest)
   {
      struct Requester *req = w->FirstRequest;
      if(x >= req->LeftEdge && y >= req->TopEdge &&
         x < req->LeftEdge + req->Width && y < req->TopEdge + req->Height)
         shim_gadget_press(w, req, x, y, qual);
      else
         shim_gadget_deactivate(w);
      return;
   }
   if(has_titlebar(w) && y < w->BorderTop)
   {
      if((w->Flags & WINDOWCLOSE) && x < CLOSE_WIDTH)
         shim_idcmp(w, CLOSEWINDOW, 0, qual, NULL);
      else if(w->Flags & WINDOWDRAG)
      {
         drag = sw;
         drag_dx = x;
         drag_dy = y;
      }
      return;
   }
   if(shim_console_press(w, x, y)) return;
   if(shim_gadget_press(w, NULL, x, y, qual)) return;
   press_taken = 0;
   shim_idcmp(w, MOUSEBUTTONS, SELECTDOWN, qual, NULL);
}

void shim_input_key(struct ShimScreen *s, UWORD rawkey, UBYTE ascii,
                    UWORD qual)
{
   struct Window *w;
   (void)s;
   if(!active || shim_menu_active()) return;
   w = &active->window;
   if(shim_gadget_key(rawkey, ascii, qual)) return;
   if(!(rawkey & IECODE_UP_PREFIX) && ascii &&
      (qual & (IEQUALIFIER_LCOMMAND | IEQUALIFIER_RCOMMAND |
               IEQUALIFIER_LALT | IEQUALIFIER_RALT)) &&
      shim_menu_shortcut(w, ascii, qual))
      return;
   if(ascii && !(rawkey & IECODE_UP_PREFIX) && (w->IDCMPFlags & VANILLAKEY))
      shim_idcmp(w, VANILLAKEY, ascii, qual, NULL);
   else
      shim_idcmp(w, RAWKEY, rawkey, qual, NULL);
}

BOOL shim_input_wheel(struct ShimScreen *s, BOOL up)
{
   struct ShimWindow *sw;
   if(s != shim_front_screen() || shim_menu_active() ||
      shim_gadget_tracking() || drag)
      return(FALSE);
   if(!(sw = window_at(s, mouse_x, mouse_y)) || sw->window.FirstRequest)
      return(FALSE);
   return(shim_console_wheel(&sw->window, up ? -3 : 3));
}

/* The host window (s) or the whole display (s NULL: quit) is being
 * closed: CLOSEWINDOW to the active window if it takes it, else to the
 * frontmost window on that screen that does. Only if none does is the
 * program ended. */
void shim_input_close(struct ShimScreen *s)
{
   struct ShimWindow *sw, *best = NULL;
   if(active && (active->window.IDCMPFlags & CLOSEWINDOW) &&
      (!s || active->window.WScreen == &s->screen))
      best = active;
   if(!best)
      for(sw = shim_windows; sw; sw = sw->next)
         if((sw->window.IDCMPFlags & CLOSEWINDOW) && sw->window.UserPort &&
            (!s || sw->window.WScreen == &s->screen) &&
            (!best || sw->layer.z > best->layer.z))
            best = sw;
   if(best)
   {
      shim_idcmp(&best->window, CLOSEWINDOW, 0, 0, NULL);
      return;
   }
   fprintf(stderr, "amigashim: display closed: ending the program\n");
   exit(0);
}

void shim_input_tick(void)
{
   if(active) shim_idcmp(&active->window, INTUITICKS, 0, 0, NULL);
}
