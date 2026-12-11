/* console.device: a text console in a window, for output.
 *
 * OpenDevice("console.device", CONU_STANDARD or CONU_CHARMAP, io, 0)
 * with io_Data pointing at an open window attaches a console to the
 * window's inside (within its borders). CMD_WRITE writes io_Length bytes
 * of io_Data (io_Length -1: up to the NUL) in the window's font, pen 1
 * on pen 0, as the Amiga's console does by default:
 *   printable characters, wrapping at the right edge;
 *   LF  new line (the console's default line-feed mode: to column 0);
 *   CR  column 0;  BS  one column back;  TAB to the next multiple of 8;
 *   FF  clear the console;
 *   ESC [ ... and CSI ... control sequences are read and ignored.
 * Writing below the last line scrolls the text up. The console keeps its
 * last 1000 lines (of up to 256 characters), so it redraws them itself
 * when it scrolls, and when its window is resized
 * (shim_console_window_size()): it then has as many columns and lines as
 * fit (lines are not wrapped again), with the last line at the bottom.
 *
 * Unlike the Amiga's, the console has a scroll bar on the right of the
 * window (when there are more lines than show), to look back at older
 * lines: clicking above or below the knob
 * moves a page, dragging the knob moves the text with it, and the mouse
 * wheel over the window moves three lines (shim_console_press(), ..._wheel()
 * from shim_intuition.c). Writing to the console shows its end again.
 *
 * In a host-pixel window (WA_HostPixels: amiga_host.h) the window's
 * font is the Amiga's 8-pixel one, which would be tiny there, so the
 * console uses the desktop's fixed-width font ("monospace") at that
 * size times HostScale() instead, as an Amiga window would show.
 *
 * Not provided: input (CMD_READ), the cursor, the control sequences'
 * effects, keymaps, and CONU_LIBRARY (RawKeyConvert()). Those requests
 * fail with IOERR_NOCMD, or IOERR_OPENFAIL for the unit. */
#include <stdlib.h>
#include <string.h>
#include <proto/exec.h>
#include <proto/graphics.h>
#include <proto/diskfont.h>
#include <intuition/intuition.h>
#include <devices/console.h>
#include "shim_internal.h"
#include "shim_device.h"

/* Lines kept (the oldest are dropped) and the widest line kept */
#define CON_LINES 1000
#define CON_W     256

struct ShimConsole {
   struct ShimConsole *next; /* all open consoles                       */
   struct Window *win;
   int   left, top;          /* inside the borders, in the window       */
   int   iw, ih;             /* the inside's size                       */
   int   cols, rows;         /* the text area, in characters            */
   int   cw, ch, base;       /* character cell and baseline             */
   int   sbw;                /* the scroll bar's width                  */
   int   col;                /* cursor column, on the last line         */
   int   esc;                /* 0, or inside an ESC/CSI sequence        */
   char *text;               /* CON_LINES x CON_W, a ring, ' ' if empty */
   int   first;              /* the ring's oldest line                  */
   int   nlines;             /* lines in it (at least 1: the cursor's)  */
   int   view;               /* the line shown at the top, from oldest  */
   struct TextFont *font;    /* opened for a host-pixel window, or NULL */
   struct TextFont *was;     /* the window's font before it             */
};

#define CON(io) ((struct ShimConsole *)(io)->io_Unit)

static struct ShimConsole *consoles = NULL;

/* The scroll bar being dragged, and where in the knob it was taken */
static struct ShimConsole *dragging = NULL;
static int                 drag_grab;

static char *con_line(struct ShimConsole *c, int i)
{
   return(c->text + (size_t)((c->first + i) % CON_LINES) * CON_W);
}

/* The top line when the last one is at the bottom */
static int con_bottom(struct ShimConsole *c)
{
   return(c->nlines > c->rows ? c->nlines - c->rows : 0);
}

static void con_draw_row(struct ShimConsole *c, int row)
{
   struct RastPort *rp = c->win->RPort;
   int y = c->top + row * c->ch, i = c->view + row;

   SetDrMd(rp, JAM2);
   SetAPen(rp, 0);
   RectFill(rp, c->left, y, c->left + c->cols * c->cw - 1, y + c->ch - 1);
   if(i >= c->nlines) return;
   SetAPen(rp, 1);
   SetBPen(rp, 0);
   Move(rp, c->left, y + c->base);
   Text(rp, (CONST_STRPTR)con_line(c, i), (ULONG)c->cols);
}

/* The scroll bar's track (y and height, in the window) and knob */
static void con_knob(struct ShimConsole *c, int *ty, int *th, int *ky,
                     int *kh)
{
   int total = c->nlines > c->rows ? c->nlines : c->rows;
   int range = total - c->rows;

   *ty = c->top + 2;
   *th = c->ih - 4;
   if(*th < 1) *th = 1;
   *kh = (int)((long)*th * c->rows / total);
   if(*kh < c->sbw) *kh = c->sbw;
   if(*kh > *th) *kh = *th;
   *ky = *ty + (range ? (int)((long)(*th - *kh) * c->view / range) : 0);
}

/* The scroll bar, on the right of the inside: a line on its left, the
 * knob a bar with rounded ends. Only when there are more lines than
 * show; its room is kept empty otherwise (so the text does not move) */
static void con_draw_bar(struct ShimConsole *c)
{
   struct RastPort *rp = c->win->RPort;
   int x = c->left + c->iw - c->sbw, ty, th, ky, kh, kx0, kx1;

   if(c->iw < c->sbw || c->ih < 1) return;
   SetDrMd(rp, JAM2);
   SetAPen(rp, 0);
   RectFill(rp, x, c->top, x + c->sbw - 1, c->top + c->ih - 1);
   if(c->nlines <= c->rows) return;       /* all of it shows: no bar */
   SetAPen(rp, 1);
   RectFill(rp, x, c->top, x, c->top + c->ih - 1);
   con_knob(c, &ty, &th, &ky, &kh);
   kx0 = x + 1 + c->sbw / 4;
   kx1 = x + c->sbw - 1 - c->sbw / 4;
   if(kx1 < kx0) kx1 = kx0;
   if(kh > 2 && kx1 > kx0)
   {
      RectFill(rp, kx0, ky + 1, kx1, ky + kh - 2);
      RectFill(rp, kx0 + 1, ky, kx1 - 1, ky);
      RectFill(rp, kx0 + 1, ky + kh - 1, kx1 - 1, ky + kh - 1);
   }
   else
      RectFill(rp, kx0, ky, kx1, ky + kh - 1);
}

static void con_redraw(struct ShimConsole *c)
{
   int r;
   for(r = 0; r < c->rows; r++) con_draw_row(c, r);
   con_draw_bar(c);
}

/* Show from line `view` (kept within the text) */
static void con_scroll_to(struct ShimConsole *c, int view)
{
   int bottom = con_bottom(c);
   if(view > bottom) view = bottom;
   if(view < 0) view = 0;
   if(view == c->view) return;
   c->view = view;
   con_redraw(c);
}

static void con_clear(struct ShimConsole *c)
{
   memset(c->text, ' ', (size_t)CON_LINES * CON_W);
   c->first  = 0;
   c->nlines = 1;
   c->col    = 0;
   c->view   = 0;
   con_redraw(c);
}

/* Down a line: a new last line, the oldest dropped when there are
 * CON_LINES; the text scrolls up when the new line is below the bottom */
static void con_newline(struct ShimConsole *c)
{
   c->col = 0;
   if(c->nlines < CON_LINES)
      c->nlines++;
   else
      c->first = (c->first + 1) % CON_LINES;
   memset(con_line(c, c->nlines - 1), ' ', CON_W);
   if(c->nlines > c->rows || c->view)
   {
      c->view = con_bottom(c);
      con_redraw(c);
   }
   else
      con_draw_bar(c);
}

static void con_put(struct ShimConsole *c, UBYTE ch)
{
   struct RastPort *rp = c->win->RPort;
   char s = (char)ch;
   int  row;

   if(c->col >= c->cols) con_newline(c);
   if(c->col >= CON_W) return;
   con_line(c, c->nlines - 1)[c->col] = s;
   row = c->nlines - 1 - c->view;
   if(row >= 0 && row < c->rows)
   {
      SetDrMd(rp, JAM2);
      SetAPen(rp, 1);
      SetBPen(rp, 0);
      Move(rp, c->left + c->col * c->cw, c->top + row * c->ch + c->base);
      Text(rp, (CONST_STRPTR)&s, 1);
   }
   c->col++;
}

static void con_write(struct ShimConsole *c, const UBYTE *p, LONG n)
{
   LONG i;

   /* Output shows the end of the text, as a terminal does */
   if(n > 0 && c->view != con_bottom(c))
   {
      c->view = con_bottom(c);
      con_redraw(c);
   }
   for(i = 0; i < n; i++)
   {
      UBYTE ch = p[i];

      /* Control sequences: ESC [ or CSI, parameters, a final byte */
      if(c->esc == 1)                      /* after ESC */
      {
         c->esc = (ch == '[') ? 2 : 0;
         continue;
      }
      if(c->esc == 2)
      {
         if(ch >= 0x40 && ch <= 0x7E) c->esc = 0;
         continue;
      }
      switch(ch)
      {
      case 0x1B: c->esc = 1; break;
      case 0x9B: c->esc = 2; break;
      case '\n': con_newline(c); break;
      case '\r': c->col = 0; break;
      case '\b': if(c->col > 0) c->col--; break;
      case '\t':
         c->col = (c->col / 8 + 1) * 8;
         if(c->col > c->cols) c->col = c->cols;
         break;
      case '\f': con_clear(c); break;
      default:
         if(ch >= 0x20 && ch != 0x7F && !(ch >= 0x80 && ch < 0xA0))
            con_put(c, ch);
         break;
      }
   }
}

/* The text area and scroll bar for the window's inside */
static void con_size(struct ShimConsole *c)
{
   struct Window *w = c->win;
   c->left = w->BorderLeft;
   c->top  = w->BorderTop;
   c->iw   = w->Width  - w->BorderLeft - w->BorderRight;
   c->ih   = w->Height - w->BorderTop  - w->BorderBottom;
   c->cols = (c->iw - c->sbw) / c->cw;
   c->rows = c->ih / c->ch;
   if(c->cols < 1)     c->cols = 1;
   if(c->cols > CON_W) c->cols = CON_W;
   if(c->rows < 1)     c->rows = 1;
}

/* The window's size changed: as many columns and lines as now fit (the
 * lines are not wrapped again), the last line still at the bottom if it
 * was, older lines coming back into view if there is more room */
static void con_fit(struct ShimConsole *c)
{
   struct RastPort *rp = c->win->RPort;
   BOOL at_bottom = c->view == con_bottom(c);

   con_size(c);
   if(at_bottom || c->view > con_bottom(c)) c->view = con_bottom(c);
   if(c->col > c->cols) c->col = c->cols;
   SetDrMd(rp, JAM2);
   SetAPen(rp, 0);
   if(c->iw > 0 && c->ih > 0)
      RectFill(rp, c->left, c->top, c->left + c->iw - 1, c->top + c->ih - 1);
   con_redraw(c);
}

void shim_console_window_size(struct Window *w)
{
   struct ShimConsole *c;
   for(c = consoles; c; c = c->next)
      if(c->win == w) con_fit(c);
}

static struct ShimConsole *con_of(struct Window *w)
{
   struct ShimConsole *c;
   for(c = consoles; c; c = c->next)
      if(c->win == w) return(c);
   return(NULL);
}

BOOL shim_console_press(struct Window *w, int x, int y)
{
   struct ShimConsole *c = con_of(w);
   int ty, th, ky, kh;

   if(!c || c->nlines <= c->rows || x < c->left + c->iw - c->sbw || x >= c->left + c->iw ||
      y < c->top || y >= c->top + c->ih)
      return(FALSE);
   con_knob(c, &ty, &th, &ky, &kh);
   if(y < ky)
      con_scroll_to(c, c->view - (c->rows > 1 ? c->rows - 1 : 1));
   else if(y >= ky + kh)
      con_scroll_to(c, c->view + (c->rows > 1 ? c->rows - 1 : 1));
   else
   {
      dragging  = c;
      drag_grab = y - ky;
   }
   return(TRUE);
}

BOOL shim_console_dragging(void)
{
   return(dragging != NULL);
}

void shim_console_drag(int x, int y)
{
   struct ShimConsole *c = dragging;
   int ty, th, ky, kh, range;

   if(!c) return;
   y -= c->win->TopEdge;
   (void)x;
   con_knob(c, &ty, &th, &ky, &kh);
   range = con_bottom(c);
   if(th > kh && range)
      con_scroll_to(c, (int)(((long)(y - drag_grab - ty) * range +
                              (th - kh) / 2) / (th - kh)));
}

void shim_console_release(void)
{
   dragging = NULL;
}

BOOL shim_console_wheel(struct Window *w, int lines)
{
   struct ShimConsole *c = con_of(w);
   if(!c) return(FALSE);
   con_scroll_to(c, c->view + lines);
   return(TRUE);
}

static BYTE con_open(ULONG unit, struct IORequest *io, ULONG flags)
{
   struct IOStdReq    *std = (struct IOStdReq *)io;
   struct Window      *w   = (struct Window *)std->io_Data;
   struct ShimConsole *c;
   (void)flags;
   if((LONG)unit != CONU_STANDARD && (LONG)unit != CONU_CHARMAP &&
      (LONG)unit != CONU_SNIPMAP)
      return(IOERR_OPENFAIL);
   if(!w || !w->RPort) return(IOERR_OPENFAIL);
   if(!(c = calloc(1, sizeof(*c)))) return(IOERR_OPENFAIL);
   c->win  = w;
   {
      const struct ShimLayer *l = (const struct ShimLayer *)w->WLayer;
      if(l && l->host && l->pscale > 1)
      {
         struct TextAttr ta;
         int size = w->RPort->TxHeight ? w->RPort->TxHeight : SHIM_FONT_H;
         ta.ta_Name  = (STRPTR)"monospace.font";
         ta.ta_YSize = (UWORD)(size * l->pscale);
         ta.ta_Style = 0;
         ta.ta_Flags = 0;
         if((c->font = OpenDiskFont(&ta)) != NULL)
         {
            c->was = w->RPort->Font;
            SetFont(w->RPort, c->font);
         }
      }
   }
   c->cw   = w->RPort->TxWidth  ? w->RPort->TxWidth  : SHIM_FONT_W;
   c->ch   = w->RPort->TxHeight ? w->RPort->TxHeight : SHIM_FONT_H;
   c->base = w->RPort->TxBaseline;
   c->sbw  = c->cw + c->cw / 2;
   con_size(c);
   if(!(c->text = malloc((size_t)CON_LINES * CON_W)))
   {
      free(c);
      return(IOERR_OPENFAIL);
   }
   memset(c->text, ' ', (size_t)CON_LINES * CON_W);
   c->nlines = 1;
   c->next  = consoles;
   consoles = c;
   io->io_Unit = (struct Unit *)c;
   con_draw_bar(c);
   return(0);
}

static void con_close(struct IORequest *io)
{
   struct ShimConsole *c = CON(io), **pp;
   if(!c) return;
   for(pp = &consoles; *pp; pp = &(*pp)->next)
      if(*pp == c) { *pp = c->next; break; }
   if(dragging == c) dragging = NULL;
   if(c->font)
   {
      if(c->win->RPort->Font == c->font)
      {
         if(c->was) SetFont(c->win->RPort, c->was);
         else       c->win->RPort->Font = NULL;
      }
      CloseFont(c->font);
   }
   free(c->text);
   free(c);
   io->io_Unit = NULL;
}

static void con_begin(struct IORequest *io)
{
   struct IOStdReq    *std = (struct IOStdReq *)io;
   struct ShimConsole *c   = CON(io);
   LONG n;

   io->io_Error = 0;
   std->io_Actual = 0;
   switch(io->io_Command)
   {
   case CMD_WRITE:
      if(!c || !std->io_Data) { io->io_Error = IOERR_BADADDRESS; break; }
      n = (LONG)std->io_Length;
      if(n == -1) n = (LONG)strlen((const char *)std->io_Data);
      if(n < 0) { io->io_Error = IOERR_BADLENGTH; break; }
      con_write(c, (const UBYTE *)std->io_Data, n);
      std->io_Actual = (ULONG)n;
      break;
   default:
      io->io_Error = IOERR_NOCMD;
      break;
   }
   shim_io_done(io);
}

const struct ShimDeviceOps shim_console_device = {
   "console.device", con_open, con_close, con_begin, NULL
};
