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
 * characters, so it redraws them itself when it scrolls, and when its
 * window is resized (shim_console_window_size()): it then has as many
 * columns and lines as fit, keeping the text at the cursor's line and
 * those above it (lines are not wrapped again).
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

struct ShimConsole {
   struct ShimConsole *next; /* all open consoles                       */
   struct Window *win;
   int   left, top;          /* inside the borders, in the window       */
   int   cols, rows;
   int   cw, ch, base;       /* character cell and baseline             */
   int   col, row;           /* cursor                                  */
   int   esc;                /* 0, or inside an ESC/CSI sequence        */
   char *text;               /* rows x cols characters, ' ' when empty  */
   struct TextFont *font;    /* opened for a host-pixel window, or NULL */
   struct TextFont *was;     /* the window's font before it             */
};

#define CON(io) ((struct ShimConsole *)(io)->io_Unit)

static struct ShimConsole *consoles = NULL;

static void con_draw_row(struct ShimConsole *c, int row)
{
   struct RastPort *rp = c->win->RPort;
   int y = c->top + row * c->ch;

   SetDrMd(rp, JAM2);
   SetAPen(rp, 0);
   RectFill(rp, c->left, y, c->left + c->cols * c->cw - 1, y + c->ch - 1);
   SetAPen(rp, 1);
   SetBPen(rp, 0);
   Move(rp, c->left, y + c->base);
   Text(rp, (CONST_STRPTR)(c->text + (size_t)row * c->cols), (ULONG)c->cols);
}

static void con_clear(struct ShimConsole *c)
{
   int r;
   memset(c->text, ' ', (size_t)c->rows * c->cols);
   for(r = 0; r < c->rows; r++) con_draw_row(c, r);
   c->col = c->row = 0;
}

/* Down a line, scrolling at the bottom */
static void con_newline(struct ShimConsole *c)
{
   int r;
   c->col = 0;
   if(++c->row < c->rows) return;
   c->row = c->rows - 1;
   memmove(c->text, c->text + c->cols, (size_t)(c->rows - 1) * c->cols);
   memset(c->text + (size_t)(c->rows - 1) * c->cols, ' ', (size_t)c->cols);
   for(r = 0; r < c->rows; r++) con_draw_row(c, r);
}

static void con_put(struct ShimConsole *c, UBYTE ch)
{
   struct RastPort *rp = c->win->RPort;
   char s = (char)ch;

   if(c->col >= c->cols) con_newline(c);
   c->text[(size_t)c->row * c->cols + c->col] = s;
   SetDrMd(rp, JAM2);
   SetAPen(rp, 1);
   SetBPen(rp, 0);
   Move(rp, c->left + c->col * c->cw, c->top + c->row * c->ch + c->base);
   Text(rp, (CONST_STRPTR)&s, 1);
   c->col++;
}

static void con_write(struct ShimConsole *c, const UBYTE *p, LONG n)
{
   LONG i;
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

/* The window's size changed: a grid that fits its inside, with the old
 * one's text, its bottom line the cursor's (or as low as it was) */
static void con_fit(struct ShimConsole *c)
{
   struct Window *w = c->win;
   int iw = w->Width  - w->BorderLeft - w->BorderRight;
   int ih = w->Height - w->BorderTop  - w->BorderBottom;
   int cols = iw / c->cw, rows = ih / c->ch, r, n, drop;
   char *text;

   if(cols < 1) cols = 1;
   if(rows < 1) rows = 1;
   if(cols != c->cols || rows != c->rows)
   {
      if(!(text = malloc((size_t)rows * cols))) return;
      memset(text, ' ', (size_t)rows * cols);
      drop = c->row - (rows - 1);              /* lines lost at the top  */
      if(drop < 0) drop = 0;
      n = cols < c->cols ? cols : c->cols;
      for(r = drop; r < c->rows && r - drop < rows; r++)
         memcpy(text + (size_t)(r - drop) * cols,
                c->text + (size_t)r * c->cols, (size_t)n);
      free(c->text);
      c->text = text;
      c->row -= drop;
      c->cols = cols;
      c->rows = rows;
      if(c->col > cols) c->col = cols;
   }
   SetDrMd(w->RPort, JAM2);
   SetAPen(w->RPort, 0);
   if(iw > 0 && ih > 0)
      RectFill(w->RPort, c->left, c->top, c->left + iw - 1, c->top + ih - 1);
   for(r = 0; r < c->rows; r++) con_draw_row(c, r);
}

void shim_console_window_size(struct Window *w)
{
   struct ShimConsole *c;
   for(c = consoles; c; c = c->next)
      if(c->win == w) con_fit(c);
}

static BYTE con_open(ULONG unit, struct IORequest *io, ULONG flags)
{
   struct IOStdReq    *std = (struct IOStdReq *)io;
   struct Window      *w   = (struct Window *)std->io_Data;
   struct ShimConsole *c;
   int iw, ih;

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
   c->left = w->BorderLeft;
   c->top  = w->BorderTop;
   iw = w->Width  - w->BorderLeft - w->BorderRight;
   ih = w->Height - w->BorderTop  - w->BorderBottom;
   c->cols = iw / c->cw;
   c->rows = ih / c->ch;
   if(c->cols < 1) c->cols = 1;
   if(c->rows < 1) c->rows = 1;
   if(!(c->text = malloc((size_t)c->rows * c->cols)))
   {
      free(c);
      return(IOERR_OPENFAIL);
   }
   memset(c->text, ' ', (size_t)c->rows * c->cols);
   c->next  = consoles;
   consoles = c;
   io->io_Unit = (struct Unit *)c;
   return(0);
}

static void con_close(struct IORequest *io)
{
   struct ShimConsole *c = CON(io), **pp;
   if(!c) return;
   for(pp = &consoles; *pp; pp = &(*pp)->next)
      if(*pp == c) { *pp = c->next; break; }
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
