/* Intuition menus. Holding the right button over the active window shows
 * its menu strip in the screen's title bar; releasing it over an enabled
 * item (or sub-item) sends MENUPICK with FULLMENUNUM(menu, item, sub),
 * or MENUNULL anywhere else. CHECKIT items are checked, MENUTOGGLE ones
 * toggled, and MutualExclude is applied. Amiga-key shortcuts (COMMSEQ)
 * are typed with the Windows/Super key or Alt held. Multiple selection
 * with the left button while the menu is shown is not supported: each
 * MENUPICK carries one item (NextSelect = MENUNULL). */
#include <ctype.h>
#include "shim_internal.h"

#define BAR_ROWS 11            /* screen title bar: BarHeight + 1      */

static struct {
   struct ShimScreen *s;
   struct Window     *w;
   struct Menu       *menu;     /* title under the pointer, shown      */
   struct MenuItem   *item;     /* highlighted item                    */
   struct MenuItem   *sub;      /* highlighted sub-item                */
   struct MenuItem   *subof;    /* item whose sub-items are shown      */
   struct ShimCover  *bar, *items, *subs;
   struct ShimLayer   layer;    /* draws on top of everything          */
   struct RastPort    rp;
   int                ix, iy, iw, ih;    /* items box                  */
   int                sx, sy, sw, sh;    /* sub-items box              */
} m;

/* ================================================================ */
/* Strip navigation                                                  */
/* ================================================================ */
static struct Menu *menu_n(struct Menu *strip, int n)
{
   for(; strip && n > 0; n--) strip = strip->NextMenu;
   return(strip);
}

static struct MenuItem *item_n(struct MenuItem *it, int n)
{
   for(; it && n > 0; n--) it = it->NextItem;
   return(it);
}

static int index_of(struct MenuItem *list, struct MenuItem *it)
{
   int n = 0;
   for(; list; list = list->NextItem, n++) if(list == it) return(n);
   return(-1);
}

struct MenuItem *ItemAddress(struct Menu *menuStrip, UWORD menuNumber)
{
   struct Menu     *mu;
   struct MenuItem *it;
   if(menuNumber == MENUNULL) return(NULL);
   if(!(mu = menu_n(menuStrip, MENUNUM(menuNumber)))) return(NULL);
   if(ITEMNUM(menuNumber) == NOITEM) return(NULL);
   if(!(it = item_n(mu->FirstItem, ITEMNUM(menuNumber)))) return(NULL);
   if(SUBNUM(menuNumber) != NOSUB && it->SubItem)
      it = item_n(it->SubItem, SUBNUM(menuNumber));
   return(it);
}

BOOL SetMenuStrip(struct Window *window, struct Menu *menu)
{
   if(!window) return(FALSE);
   window->MenuStrip = menu;
   shim_native_menus(window);
   return(TRUE);
}

void ClearMenuStrip(struct Window *window)
{
   if(!window) return;
   shim_menu_cancel_window(window);
   window->MenuStrip = NULL;
   shim_native_menus(window);
}

static void on_off(struct Window *w, UWORD num, BOOL on)
{
   struct Menu *mu;
   struct MenuItem *it;
   if(!w || !(mu = menu_n(w->MenuStrip, MENUNUM(num)))) return;
   if(ITEMNUM(num) == NOITEM)
   {
      if(on) mu->Flags |= MENUENABLED; else mu->Flags &= (UWORD)~MENUENABLED;
      shim_native_menus(w);
      return;
   }
   if(!(it = item_n(mu->FirstItem, ITEMNUM(num)))) return;
   if(SUBNUM(num) != NOSUB && it->SubItem)
      if(!(it = item_n(it->SubItem, SUBNUM(num)))) return;
   if(on) it->Flags |= ITEMENABLED; else it->Flags &= (UWORD)~ITEMENABLED;
   shim_native_menus(w);
}

void OnMenu(struct Window *window, UWORD menuNumber)
{
   on_off(window, menuNumber, TRUE);
}

void OffMenu(struct Window *window, UWORD menuNumber)
{
   on_off(window, menuNumber, FALSE);
}

/* ================================================================ */
/* Drawing                                                           */
/* ================================================================ */
static void ghost_rect(int x, int y, int w, int h)
{
   int i, j, pen = shim_pen(m.s, SHIM_BLOCKPEN);
   for(j = 0; j < h; j++)
      for(i = (j & 1) * 2; i < w; i += 4)
         shim_rp_pixel(&m.rp, x + i, y + j, SHIM_OP_PEN, pen);
}

static void xor_rect(int x, int y, int w, int h)
{
   shim_rp_rect(&m.rp, x, y, x + w - 1, y + h - 1, SHIM_OP_XOR, 0);
}

static void xor_frame(int x, int y, int w, int h)
{
   int i;
   for(i = 0; i < w; i++)
   {
      shim_rp_pixel(&m.rp, x + i, y, SHIM_OP_XOR, 0);
      shim_rp_pixel(&m.rp, x + i, y + h - 1, SHIM_OP_XOR, 0);
   }
   for(i = 1; i < h - 1; i++)
   {
      shim_rp_pixel(&m.rp, x, y + i, SHIM_OP_XOR, 0);
      shim_rp_pixel(&m.rp, x + w - 1, y + i, SHIM_OP_XOR, 0);
   }
}

static void draw_bar(void)
{
   struct Menu *mu;
   int w = m.s->screen.Width;
   shim_rp_rect(&m.rp, 0, 0, w - 1, BAR_ROWS - 2, SHIM_OP_PEN,
                shim_pen(m.s, SHIM_BLOCKPEN));
   shim_rp_line(&m.rp, 0, BAR_ROWS - 1, w - 1, BAR_ROWS - 1, SHIM_OP_PEN,
                shim_pen(m.s, SHIM_DETAILPEN));
   for(mu = m.w->MenuStrip; mu; mu = mu->NextMenu)
   {
      if(mu->MenuName)
         shim_rp_text(&m.rp, mu->LeftEdge + 4, 1, (const char *)mu->MenuName,
                      (int)strlen((const char *)mu->MenuName),
                      shim_pen(m.s, SHIM_DETAILPEN), 0, JAM1);
      if(!(mu->Flags & MENUENABLED))
         ghost_rect(mu->LeftEdge, 0, mu->Width, BAR_ROWS - 1);
   }
}

/* The checkmark: the window's CheckMark image or a drawn tick */
static void draw_check(int x, int y, int h)
{
   int ty = y + (h - 8) / 2, pen = shim_pen(m.s, SHIM_DETAILPEN);
   if(m.w->CheckMark) { shim_rp_image(&m.rp, m.w->CheckMark, x, ty); return; }
   shim_rp_line(&m.rp, x + 2, ty + 4, x + 5, ty + 7, SHIM_OP_PEN, pen);
   shim_rp_line(&m.rp, x + 3, ty + 4, x + 6, ty + 7, SHIM_OP_PEN, pen);
   shim_rp_line(&m.rp, x + 6, ty + 7, x + 12, ty + 1, SHIM_OP_PEN, pen);
   shim_rp_line(&m.rp, x + 7, ty + 7, x + 13, ty + 1, SHIM_OP_PEN, pen);
}

static void draw_item(struct MenuItem *it, int x, int y, BOOL enabled,
                      BOOL selected)
{
   APTR fill = it->ItemFill;
   if(selected && (it->Flags & HIGHFLAGS) == HIGHIMAGE && it->SelectFill)
      fill = it->SelectFill;
   shim_rp_rect(&m.rp, x, y, x + it->Width - 1, y + it->Height - 1,
                SHIM_OP_PEN, shim_pen(m.s, SHIM_BLOCKPEN));
   if(fill)
   {
      if(it->Flags & ITEMTEXT) PrintIText(&m.rp, fill, x, y);
      else shim_rp_image(&m.rp, fill, x, y);
   }
   if((it->Flags & CHECKIT) && (it->Flags & CHECKED))
      draw_check(x, y, it->Height);
   if(it->Flags & COMMSEQ)
   {
      char c = it->Command;
      int  cx = x + it->Width - 2 * SHIM_FONT_W - 4;
      int  cy = y + (it->Height - SHIM_FONT_H) / 2;
      int  fg = shim_pen(m.s, SHIM_DETAILPEN), bg = shim_pen(m.s, SHIM_BLOCKPEN);
      shim_rp_text(&m.rp, cx, cy, "A", 1, bg, fg, JAM2);   /* Amiga key */
      shim_rp_text(&m.rp, cx + SHIM_FONT_W, cy, &c, 1, fg, 0, JAM1);
   }
   if(it->SubItem)
      shim_rp_text(&m.rp, x + it->Width - SHIM_FONT_W, y +
                   (it->Height - SHIM_FONT_H) / 2, "\xBB", 1,
                   shim_pen(m.s, SHIM_DETAILPEN), 0, JAM1);
   if(!enabled) ghost_rect(x, y, it->Width, it->Height);
}

static void item_box(struct MenuItem *list, int ox, int oy, int *bx, int *by,
                     int *bw, int *bh)
{
   int x0 = 32767, y0 = 32767, x1 = -32768, y1 = -32768;
   for(; list; list = list->NextItem)
   {
      if(ox + list->LeftEdge < x0) x0 = ox + list->LeftEdge;
      if(oy + list->TopEdge < y0) y0 = oy + list->TopEdge;
      if(ox + list->LeftEdge + list->Width > x1)
         x1 = ox + list->LeftEdge + list->Width;
      if(oy + list->TopEdge + list->Height > y1)
         y1 = oy + list->TopEdge + list->Height;
   }
   *bx = x0 - 4; *by = y0 - 2;
   *bw = x1 - x0 + 8; *bh = y1 - y0 + 4;
}

/* Show a list of items in a box; returns the cover */
static struct ShimCover *show_list(struct MenuItem *list, int ox, int oy,
                                   BOOL enabled, int z, int *bx, int *by,
                                   int *bw, int *bh)
{
   struct ShimCover *c;
   struct MenuItem  *it;
   int x1, y1;
   item_box(list, ox, oy, bx, by, bw, bh);
   c = shim_cover_add(m.s, *bx, *by, *bw, *bh, z);
   x1 = *bx + *bw - 1; y1 = *by + *bh - 1;
   shim_rp_rect(&m.rp, *bx, *by, x1, y1, SHIM_OP_PEN,
                shim_pen(m.s, SHIM_BLOCKPEN));
   shim_rp_line(&m.rp, *bx, *by, x1, *by, SHIM_OP_PEN,
                shim_pen(m.s, SHIM_DETAILPEN));
   shim_rp_line(&m.rp, *bx, y1, x1, y1, SHIM_OP_PEN,
                shim_pen(m.s, SHIM_DETAILPEN));
   shim_rp_line(&m.rp, *bx, *by, *bx, y1, SHIM_OP_PEN,
                shim_pen(m.s, SHIM_DETAILPEN));
   shim_rp_line(&m.rp, x1, *by, x1, y1, SHIM_OP_PEN,
                shim_pen(m.s, SHIM_DETAILPEN));
   for(it = list; it; it = it->NextItem)
      draw_item(it, ox + it->LeftEdge, oy + it->TopEdge,
                enabled && (it->Flags & ITEMENABLED), FALSE);
   return(c);
}

static void item_origin(struct MenuItem *it, int *x, int *y)
{
   if(it == m.sub || (m.subof && index_of(m.subof->SubItem, it) >= 0))
   {
      *x = m.menu->LeftEdge + m.subof->LeftEdge + it->LeftEdge;
      *y = BAR_ROWS + m.subof->TopEdge + it->TopEdge;
   }
   else
   {
      *x = m.menu->LeftEdge + it->LeftEdge;
      *y = BAR_ROWS + it->TopEdge;
   }
}

static BOOL item_enabled(struct MenuItem *it)
{
   if(!(m.menu->Flags & MENUENABLED) || !(it->Flags & ITEMENABLED))
      return(FALSE);
   if(m.subof && it != m.subof && index_of(m.subof->SubItem, it) >= 0)
      return((m.subof->Flags & ITEMENABLED) != 0);
   return(TRUE);
}

static void set_highlight(struct MenuItem *it, BOOL on)
{
   int x, y;
   if(!it || !item_enabled(it)) return;
   item_origin(it, &x, &y);
   switch(it->Flags & HIGHFLAGS)
   {
   case HIGHCOMP: xor_rect(x, y, it->Width, it->Height); break;
   case HIGHBOX:  xor_frame(x - 1, y - 1, it->Width + 2, it->Height + 2);
                  break;
   case HIGHIMAGE: draw_item(it, x, y, TRUE, on); break;
   default: break;
   }
}

static void hide_subs(void)
{
   if(m.sub) { set_highlight(m.sub, FALSE); m.sub = NULL; }
   if(m.subs) { shim_cover_remove(m.s, m.subs); m.subs = NULL; }
   m.subof = NULL;
}

static void hide_items(void)
{
   hide_subs();
   if(m.item) { set_highlight(m.item, FALSE); m.item = NULL; }
   if(m.items) { shim_cover_remove(m.s, m.items); m.items = NULL; }
   if(m.menu) xor_rect(m.menu->LeftEdge, 0, m.menu->Width, BAR_ROWS - 1);
   m.menu = NULL;
}

static void show_menu(struct Menu *mu)
{
   hide_items();
   m.menu = mu;
   xor_rect(mu->LeftEdge, 0, mu->Width, BAR_ROWS - 1);
   if(mu->FirstItem)
      m.items = show_list(mu->FirstItem, mu->LeftEdge, BAR_ROWS,
                          (mu->Flags & MENUENABLED) != 0, SHIM_Z_MENU + 1,
                          &m.ix, &m.iy, &m.iw, &m.ih);
}

static void show_subs(struct MenuItem *it)
{
   hide_subs();
   m.subof = it;
   m.subs = show_list(it->SubItem, m.menu->LeftEdge + it->LeftEdge,
                      BAR_ROWS + it->TopEdge, item_enabled(it),
                      SHIM_Z_MENU + 2, &m.sx, &m.sy, &m.sw, &m.sh);
}

static struct MenuItem *item_at(struct MenuItem *list, int ox, int oy,
                                int x, int y)
{
   for(; list; list = list->NextItem)
   {
      int ix = ox + list->LeftEdge, iy = oy + list->TopEdge;
      if(x >= ix && y >= iy && x < ix + list->Width && y < iy + list->Height)
         return(list);
   }
   return(NULL);
}

/* ================================================================ */
/* Input                                                             */
/* ================================================================ */
BOOL shim_menu_active(void)
{
   return(m.w != NULL);
}

void shim_menu_start(struct ShimScreen *s, struct Window *w, int x, int y)
{
   memset(&m, 0, sizeof(m));
   m.s = s;
   m.w = w;
   m.layer.screen = s;
   m.layer.z = SHIM_Z_MENU + 3;
   m.layer.layer.rp = &m.rp;
   m.layer.layer.bounds.MaxX = (WORD)(s->screen.Width - 1);
   m.layer.layer.bounds.MaxY = (WORD)(s->screen.Height - 1);
   InitRastPort(&m.rp);
   m.rp.BitMap = &s->screen.BitMap;
   m.rp.Layer = &m.layer.layer;
   w->Flags |= MENUSTATE;
   m.bar = shim_cover_add(s, 0, 0, s->screen.Width, BAR_ROWS, SHIM_Z_MENU);
   draw_bar();
   shim_menu_move(x, y);
}

void shim_menu_move(int x, int y)
{
   struct Menu     *mu;
   struct MenuItem *it;

   if(!m.w) return;
   if(y < BAR_ROWS)                           /* in the title bar */
   {
      for(mu = m.w->MenuStrip; mu; mu = mu->NextMenu)
         if(x >= mu->LeftEdge && x < mu->LeftEdge + mu->Width) break;
      if(mu && mu != m.menu) show_menu(mu);
      if(m.item) { hide_subs(); set_highlight(m.item, FALSE); m.item = NULL; }
      return;
   }
   if(!m.menu) return;
   /* in the sub-items box? */
   if(m.subs && x >= m.sx && y >= m.sy && x < m.sx + m.sw && y < m.sy + m.sh)
   {
      it = item_at(m.subof->SubItem, m.menu->LeftEdge + m.subof->LeftEdge,
                   BAR_ROWS + m.subof->TopEdge, x, y);
      if(it != m.sub)
      {
         set_highlight(m.sub, FALSE);
         m.sub = it;
         set_highlight(m.sub, TRUE);
      }
      return;
   }
   if(m.sub) { set_highlight(m.sub, FALSE); m.sub = NULL; }
   it = item_at(m.menu->FirstItem, m.menu->LeftEdge, BAR_ROWS, x, y);
   if(it == m.item) return;
   if(!it && m.subs) return;     /* keep sub-items while crossing a gap */
   hide_subs();
   set_highlight(m.item, FALSE);
   m.item = it;
   set_highlight(m.item, TRUE);
   if(it && it->SubItem && item_enabled(it)) show_subs(it);
}

static void apply_check(struct MenuItem *list, struct MenuItem *it)
{
   int n, i;
   struct MenuItem *o;
   if(!(it->Flags & CHECKIT)) return;
   if(it->Flags & MENUTOGGLE) it->Flags ^= CHECKED;
   else it->Flags |= CHECKED;
   n = index_of(list, it);
   for(o = list, i = 0; o; o = o->NextItem, i++)
      if(i != n && i < 32 && (it->MutualExclude & (1L << i)))
         o->Flags &= (UWORD)~CHECKED;
}

static void close_all(void)
{
   hide_items();
   if(m.bar) shim_cover_remove(m.s, m.bar);
   m.bar = NULL;
   if(m.w) m.w->Flags &= ~MENUSTATE;
   m.w = NULL;
}

void shim_menu_end(int x, int y, UWORD qual)
{
   struct Window *w = m.w;
   UWORD code = MENUNULL;
   int   mn, in;

   if(!w) return;
   shim_menu_move(x, y);
   if(m.menu)
   {
      for(mn = 0; menu_n(w->MenuStrip, mn) != m.menu; mn++) ;
      if(m.sub && item_enabled(m.sub))
      {
         in = index_of(m.menu->FirstItem, m.subof);
         code = (UWORD)FULLMENUNUM(mn, in, index_of(m.subof->SubItem, m.sub));
         apply_check(m.subof->SubItem, m.sub);
         m.sub->NextSelect = MENUNULL;
      }
      else if(m.item && !m.item->SubItem && item_enabled(m.item))
      {
         code = (UWORD)FULLMENUNUM(mn, index_of(m.menu->FirstItem, m.item),
                                   NOSUB);
         apply_check(m.menu->FirstItem, m.item);
         m.item->NextSelect = MENUNULL;
      }
   }
   close_all();
   shim_idcmp(w, MENUPICK, code, qual, NULL);
}

void shim_menu_cancel_window(struct Window *w)
{
   if(m.w && m.w == w) close_all();
}

/* Amiga-key shortcuts */
static BOOL try_list(struct Window *w, struct MenuItem *list, int mn,
                     int parent, UBYTE c, UWORD qual, BOOL enabled)
{
   struct MenuItem *it;
   int i;
   for(it = list, i = 0; it; it = it->NextItem, i++)
   {
      BOOL on = enabled && (it->Flags & ITEMENABLED);
      if(it->SubItem && try_list(w, it->SubItem, mn, i, c, qual, on))
         return(TRUE);
      if(on && (it->Flags & COMMSEQ) &&
         tolower((unsigned char)it->Command) == tolower(c))
      {
         UWORD code = parent < 0 ? (UWORD)FULLMENUNUM(mn, i, NOSUB)
                                 : (UWORD)FULLMENUNUM(mn, parent, i);
         apply_check(list, it);
         it->NextSelect = MENUNULL;
         shim_idcmp(w, MENUPICK, code, qual, NULL);
         return(TRUE);
      }
   }
   return(FALSE);
}

BOOL shim_menu_shortcut(struct Window *w, UBYTE ascii, UWORD qual)
{
   struct Menu *mu;
   int mn;
   if(!w->MenuStrip || (w->Flags & RMBTRAP) || w->FirstRequest) return(FALSE);
   for(mu = w->MenuStrip, mn = 0; mu; mu = mu->NextMenu, mn++)
      if(try_list(w, mu->FirstItem, mn, -1, ascii, qual,
                  (mu->Flags & MENUENABLED) != 0))
         return(TRUE);
   return(FALSE);
}

/* A pick from a host menu bar */
void shim_menu_select(struct Window *w, struct Menu *mu,
                      struct MenuItem *item, struct MenuItem *sub,
                      UWORD qual)
{
   struct Menu *p;
   int mn;
   UWORD code;

   if(!w || !mu || !item) return;
   for(p = w->MenuStrip, mn = 0; p && p != mu; p = p->NextMenu) mn++;
   if(!p || !(mu->Flags & MENUENABLED) || !(item->Flags & ITEMENABLED))
      return;
   if(sub)
   {
      if(!(sub->Flags & ITEMENABLED)) return;
      code = (UWORD)FULLMENUNUM(mn, index_of(mu->FirstItem, item),
                                index_of(item->SubItem, sub));
      apply_check(item->SubItem, sub);
      sub->NextSelect = MENUNULL;
   }
   else
   {
      if(item->SubItem) return;
      code = (UWORD)FULLMENUNUM(mn, index_of(mu->FirstItem, item), NOSUB);
      apply_check(mu->FirstItem, item);
      item->NextSelect = MENUNULL;
   }
   shim_idcmp(w, MENUPICK, code, qual, NULL);
}
