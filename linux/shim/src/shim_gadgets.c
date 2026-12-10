/* Intuition gadgets: boolean, string and proportional, in windows and in
 * requesters, with GADGETDOWN/GADGETUP/MOUSEMOVE messages as Intuition
 * 1.3/2.0 sends them.
 *
 * Highlighting: GADGHCOMP complements the select box, GADGHBOX
 * complements a frame round it, GADGHIMAGE draws SelectRender. Like
 * Intuition, refreshing a gadget does not erase it first (except string
 * and proportional gadgets, which draw their whole box), and OnGadget()
 * does not remove the ghosting OffGadget() drew.
 *
 * String gadgets: printable keys insert, Backspace/Del delete, cursor
 * left/right move (with Shift: to the start/end), Amiga-X clears,
 * Amiga-Q undoes, Return ends editing. LONGINT gadgets accept digits and
 * a sign, and set StringInfo->LongInt when editing ends. Clicking
 * elsewhere ends editing without a message (as in Intuition 1.3). */
#include "shim_internal.h"

/* The gadget being pressed (bool/prop), and the active string gadget */
static struct {
   struct Window    *w;
   struct Requester *req;
   struct Gadget    *g;
   int               inside;
   int               knob;           /* dragging a prop knob         */
   int               grab_x, grab_y; /* pointer offset in the knob   */
} track;

static struct {
   struct Window    *w;
   struct Requester *req;
   struct Gadget    *g;
} edit;

/* ================================================================ */
/* Geometry                                                          */
/* ================================================================ */
struct RastPort *shim_gadget_rp(struct Window *w, struct Requester *req)
{
   if(req)
   {
      struct ShimReq *r = shim_req_of(req);
      return(r ? &r->rp : NULL);
   }
   return(w ? w->RPort : NULL);
}

void shim_gadget_box(struct Window *w, struct Requester *req,
                     struct Gadget *g, int *x, int *y, int *wd, int *ht)
{
   int cw = req ? req->Width : w->Width, ch = req ? req->Height : w->Height;
   *x  = g->LeftEdge + ((g->Flags & GRELRIGHT)  ? cw - 1 : 0);
   *y  = g->TopEdge  + ((g->Flags & GRELBOTTOM) ? ch - 1 : 0);
   *wd = g->Width    + ((g->Flags & GRELWIDTH)  ? cw : 0);
   *ht = g->Height   + ((g->Flags & GRELHEIGHT) ? ch : 0);
}

/* Window coordinates -> the gadget list's own coordinates */
static void local(struct Requester *req, int *x, int *y)
{
   if(req) { *x -= req->LeftEdge; *y -= req->TopEdge; }
}

static BOOL hit(struct Window *w, struct Requester *req, struct Gadget *g,
                int x, int y)
{
   int gx, gy, gw, gh;
   shim_gadget_box(w, req, g, &gx, &gy, &gw, &gh);
   return(x >= gx && y >= gy && x < gx + gw && y < gy + gh);
}

static int gtype(struct Gadget *g)
{
   return(g->GadgetType & GTYP_GTYPEMASK);
}

static struct ShimScreen *scr(struct Window *w)
{
   return((struct ShimScreen *)w->WScreen);
}

/* ================================================================ */
/* Proportional gadgets                                              */
/* ================================================================ */
struct PropGeom { int ax, ay, aw, ah, kx, ky, kw, kh; };

static void prop_geom(struct Window *w, struct Requester *req,
                      struct Gadget *g, struct PropGeom *p)
{
   struct PropInfo *pi = g->SpecialInfo;
   int x, y, wd, ht, in = (pi->Flags & PROPBORDERLESS) ? 0 : 1;
   shim_gadget_box(w, req, g, &x, &y, &wd, &ht);
   p->ax = x + 2 * in; p->ay = y + in;
   p->aw = wd - 4 * in; p->ah = ht - 2 * in;
   if(p->aw < 1) p->aw = 1;
   if(p->ah < 1) p->ah = 1;
   p->kw = p->aw; p->kh = p->ah;
   p->kx = p->ax; p->ky = p->ay;
   if(pi->Flags & FREEHORIZ)
   {
      p->kw = (int)((long)p->aw * pi->HorizBody / MAXBODY);
      if(p->kw < KNOBHMIN) p->kw = KNOBHMIN;
      if(p->kw > p->aw) p->kw = p->aw;
      p->kx = p->ax + (int)((long)(p->aw - p->kw) * pi->HorizPot / MAXPOT);
   }
   if(pi->Flags & FREEVERT)
   {
      p->kh = (int)((long)p->ah * pi->VertBody / MAXBODY);
      if(p->kh < KNOBVMIN) p->kh = KNOBVMIN;
      if(p->kh > p->ah) p->kh = p->ah;
      p->ky = p->ay + (int)((long)(p->ah - p->kh) * pi->VertPot / MAXPOT);
   }
   pi->CWidth = (UWORD)p->aw;
   pi->CHeight = (UWORD)p->ah;
}

static void render_prop(struct Window *w, struct Requester *req,
                        struct Gadget *g, struct RastPort *rp)
{
   struct PropInfo *pi = g->SpecialInfo;
   struct PropGeom  p;
   int x, y, wd, ht;

   if(!pi) return;
   prop_geom(w, req, g, &p);
   shim_gadget_box(w, req, g, &x, &y, &wd, &ht);
   shim_rp_rect(rp, x, y, x + wd - 1, y + ht - 1, SHIM_OP_PEN, 0);
   if(!(pi->Flags & PROPBORDERLESS))
   {
      shim_rp_line(rp, x, y, x + wd - 1, y, SHIM_OP_PEN, 1);
      shim_rp_line(rp, x, y + ht - 1, x + wd - 1, y + ht - 1, SHIM_OP_PEN, 1);
      shim_rp_line(rp, x, y, x, y + ht - 1, SHIM_OP_PEN, 1);
      shim_rp_line(rp, x + wd - 1, y, x + wd - 1, y + ht - 1, SHIM_OP_PEN, 1);
   }
   if((pi->Flags & AUTOKNOB) || !g->GadgetRender)
   {
      int pen = scr(w)->screen.BitMap.Depth > 1
                ? shim_pen(scr(w), SHIM_FILLPEN) : 1;
      shim_rp_rect(rp, p.kx, p.ky, p.kx + p.kw - 1, p.ky + p.kh - 1,
                   SHIM_OP_PEN, pen);
   }
   else
   {
      struct Image *im = g->GadgetRender;
      shim_rp_image(rp, im, p.kx - im->LeftEdge, p.ky - im->TopEdge);
   }
}

/* Set the pots from a knob position */
static void prop_drag(struct Window *w, struct Requester *req,
                      struct Gadget *g, int kx, int ky)
{
   struct PropInfo *pi = g->SpecialInfo;
   struct PropGeom  p;
   prop_geom(w, req, g, &p);
   if((pi->Flags & FREEHORIZ) && p.aw > p.kw)
   {
      long v = (long)(kx - p.ax) * MAXPOT / (p.aw - p.kw);
      pi->HorizPot = (UWORD)(v < 0 ? 0 : v > MAXPOT ? MAXPOT : v);
   }
   if((pi->Flags & FREEVERT) && p.ah > p.kh)
   {
      long v = (long)(ky - p.ay) * MAXPOT / (p.ah - p.kh);
      pi->VertPot = (UWORD)(v < 0 ? 0 : v > MAXPOT ? MAXPOT : v);
   }
}

static UWORD step(UWORD pot, UWORD body, int dir)
{
   long v = (long)pot + dir * (long)(body ? body : 1);
   return((UWORD)(v < 0 ? 0 : v > MAXPOT ? MAXPOT : v));
}

/* ================================================================ */
/* String gadgets                                                    */
/* ================================================================ */
static int str_len(struct StringInfo *si)
{
   int n = 0;
   if(!si->Buffer) return(0);
   while(n < si->MaxChars && si->Buffer[n]) n++;
   return(n);
}

static void render_string(struct Window *w, struct Requester *req,
                          struct Gadget *g, struct RastPort *rp)
{
   struct StringInfo *si = g->SpecialInfo;
   int x, y, wd, ht, vis, len, tx, ty, n, active;

   if(!si) return;
   shim_gadget_box(w, req, g, &x, &y, &wd, &ht);
   active = edit.g == g;
   vis = wd / SHIM_FONT_W;
   if(vis < 1) vis = 1;
   len = str_len(si);
   si->NumChars = (WORD)len;
   if(si->BufferPos > len) si->BufferPos = (WORD)len;
   if(si->BufferPos < 0) si->BufferPos = 0;
   if(si->DispPos > si->BufferPos) si->DispPos = si->BufferPos;
   if(si->BufferPos >= si->DispPos + vis)
      si->DispPos = (WORD)(si->BufferPos - vis + 1);
   if(len + (active ? 1 : 0) <= vis) si->DispPos = 0;
   if(si->DispPos < 0) si->DispPos = 0;
   n = len - si->DispPos;
   if(n > vis) n = vis;
   si->DispCount = (WORD)n;

   tx = x;
   if(len < vis && !active)
   {
      if(g->Activation & STRINGCENTER) tx = x + (wd - len * SHIM_FONT_W) / 2;
      else if(g->Activation & STRINGRIGHT) tx = x + wd - len * SHIM_FONT_W;
   }
   else if(len < vis && (g->Activation & (STRINGCENTER | STRINGRIGHT)))
      tx = (g->Activation & STRINGCENTER)
           ? x + (wd - (len + 1) * SHIM_FONT_W) / 2
           : x + wd - (len + 1) * SHIM_FONT_W;
   si->CLeft = (WORD)(tx - x);
   ty = y + (ht - SHIM_FONT_H) / 2;
   si->CTop = (WORD)(ty - y);
   shim_rp_rect(rp, x, y, x + wd - 1, y + ht - 1, SHIM_OP_PEN, 0);
   if(n > 0)
      shim_rp_text(rp, tx, ty, (const char *)si->Buffer + si->DispPos, n, 1,
                   0, JAM2);
   if(active)
   {
      int cx = tx + (si->BufferPos - si->DispPos) * SHIM_FONT_W;
      shim_rp_rect(rp, cx, ty, cx + SHIM_FONT_W - 1, ty + SHIM_FONT_H - 1,
                   SHIM_OP_XOR, 0);
   }
}

/* ================================================================ */
/* Rendering                                                         */
/* ================================================================ */
static void complement_box(struct RastPort *rp, int x, int y, int w, int h)
{
   shim_rp_rect(rp, x, y, x + w - 1, y + h - 1, SHIM_OP_XOR, 0);
}

static void complement_frame(struct RastPort *rp, int x, int y, int w, int h)
{
   int x0 = x - 1, y0 = y - 1, x1 = x + w, y1 = y + h, i;
   for(i = x0; i <= x1; i++)
   {
      shim_rp_pixel(rp, i, y0, SHIM_OP_XOR, 0);
      shim_rp_pixel(rp, i, y1, SHIM_OP_XOR, 0);
   }
   for(i = y0 + 1; i < y1; i++)
   {
      shim_rp_pixel(rp, x0, i, SHIM_OP_XOR, 0);
      shim_rp_pixel(rp, x1, i, SHIM_OP_XOR, 0);
   }
}

static void highlight(struct RastPort *rp, struct Gadget *g, int x, int y,
                      int w, int h)
{
   switch(g->Flags & GADGHIGHBITS)
   {
   case GADGHCOMP: complement_box(rp, x, y, w, h); break;
   case GADGHBOX:  complement_frame(rp, x, y, w, h); break;
   default: break;
   }
}

static void ghost(struct Window *w, struct RastPort *rp, int x, int y,
                  int wd, int ht)
{
   int i, j, pen = shim_pen(scr(w), SHIM_BLOCKPEN);
   for(j = 0; j < ht; j++)
      for(i = (j & 1) * 2; i < wd; i += 4)
         shim_rp_pixel(rp, x + i, y + j, SHIM_OP_PEN, pen);
}

void shim_gadget_render(struct Window *w, struct Requester *req,
                        struct Gadget *g)
{
   struct RastPort *rp = shim_gadget_rp(w, req);
   int x, y, wd, ht, sel;
   APTR render;

   if(!rp) return;
   shim_gadget_box(w, req, g, &x, &y, &wd, &ht);
   sel = (g->Flags & SELECTED) != 0;
   switch(gtype(g))
   {
   case PROPGADGET:
      render_prop(w, req, g, rp);
      break;
   case STRGADGET:
      render_string(w, req, g, rp);
      if(g->GadgetRender) DrawBorder(rp, g->GadgetRender, x, y);
      break;
   default:
      render = g->GadgetRender;
      if(sel && (g->Flags & GADGHIGHBITS) == GADGHIMAGE && g->SelectRender)
         render = g->SelectRender;
      if(render)
      {
         if(g->Flags & GADGIMAGE) shim_rp_image(rp, render, x, y);
         else DrawBorder(rp, render, x, y);
      }
      break;
   }
   if(g->GadgetText) PrintIText(rp, g->GadgetText, x, y);
   if(sel && gtype(g) == BOOLGADGET) highlight(rp, g, x, y, wd, ht);
   if(g->Flags & GADGDISABLED) ghost(w, rp, x, y, wd, ht);
}

/* Select or deselect, showing it */
static void set_selected(struct Window *w, struct Requester *req,
                         struct Gadget *g, int on)
{
   struct RastPort *rp = shim_gadget_rp(w, req);
   int x, y, wd, ht;
   if(((g->Flags & SELECTED) != 0) == (on != 0) || !rp) return;
   if(on) g->Flags |= SELECTED; else g->Flags &= (UWORD)~SELECTED;
   shim_gadget_box(w, req, g, &x, &y, &wd, &ht);
   if((g->Flags & GADGHIGHBITS) == GADGHIMAGE) shim_gadget_render(w, req, g);
   else highlight(rp, g, x, y, wd, ht);
}

/* ================================================================ */
/* Intuition calls                                                   */
/* ================================================================ */
void RefreshGList(struct Gadget *gadgets, struct Window *window,
                  struct Requester *requester, LONG numGad)
{
   struct Gadget *g;
   if(!window) return;
   if(requester && !shim_req_of(requester)) return;   /* not shown */
   for(g = gadgets; g && numGad != 0; g = g->NextGadget, numGad--)
   {
      if(!requester && (g->GadgetType & REQGADGET)) continue;
      shim_gadget_render(window, requester, g);
   }
}

void RefreshGadgets(struct Gadget *gadgets, struct Window *window,
                    struct Requester *requester)
{
   RefreshGList(gadgets, window, requester, -1);
}

UWORD AddGList(struct Window *window, struct Gadget *gadget, UWORD position,
               WORD numGad, struct Requester *requester)
{
   struct Gadget **head, **pp, *last;
   UWORD pos = 0;
   WORD  n;

   if(!gadget || (!window && !requester)) return(0xFFFF);
   head = requester ? &requester->ReqGadget : &window->FirstGadget;
   /* the last gadget being added */
   for(last = gadget, n = 1; last->NextGadget && (numGad < 0 || n < numGad);
       last = last->NextGadget, n++) ;
   for(pp = head; *pp && pos < position; pp = &(*pp)->NextGadget) pos++;
   last->NextGadget = *pp;
   *pp = gadget;
   return(pos);
}

UWORD RemoveGList(struct Window *remPtr, struct Gadget *gadget, WORD numGad)
{
   struct Gadget **pp, *g;
   UWORD pos = 0;
   if(!remPtr || !gadget) return(0xFFFF);
   for(pp = &remPtr->FirstGadget; *pp && *pp != gadget;
       pp = &(*pp)->NextGadget) pos++;
   if(!*pp) return(0xFFFF);
   for(g = gadget; ; g = g->NextGadget)
   {
      shim_gadget_forget(g);
      if(--numGad == 0 || !g->NextGadget) break;
   }
   *pp = g->NextGadget;
   g->NextGadget = NULL;
   return(pos);
}

UWORD AddGadget(struct Window *window, struct Gadget *gadget, ULONG position)
{
   if(!window || !gadget) return(0xFFFF);
   return(AddGList(window, gadget, (UWORD)position, 1, NULL));
}

UWORD RemoveGadget(struct Window *window, struct Gadget *gadget)
{
   return(RemoveGList(window, gadget, 1));
}

/* ModifyProp/NewModifyProp: new pots and bodies, then redraw it */
void ModifyProp(struct Gadget *gadget, struct Window *window,
                struct Requester *requester, ULONG flags, ULONG horizPot,
                ULONG vertPot, ULONG horizBody, ULONG vertBody)
{
   NewModifyProp(gadget, window, requester, flags, horizPot, vertPot,
                 horizBody, vertBody, 1);
}

void NewModifyProp(struct Gadget *gadget, struct Window *window,
                   struct Requester *requester, ULONG flags, ULONG horizPot,
                   ULONG vertPot, ULONG horizBody, ULONG vertBody,
                   LONG numGad)
{
   struct PropInfo *pi;
   if(!gadget || gtype(gadget) != PROPGADGET ||
      !(pi = gadget->SpecialInfo)) return;
   pi->Flags     = (UWORD)((pi->Flags & KNOBHIT) | (flags & ~KNOBHIT));
   pi->HorizPot  = (UWORD)horizPot;
   pi->VertPot   = (UWORD)vertPot;
   pi->HorizBody = (UWORD)horizBody;
   pi->VertBody  = (UWORD)vertBody;
   (void)numGad;                       /* only this gadget is redrawn */
   if(window) shim_gadget_render(window, requester, gadget);
}

void OnGadget(struct Gadget *gadget, struct Window *window,
              struct Requester *requester)
{
   if(!gadget) return;
   gadget->Flags &= (UWORD)~GADGDISABLED;
   RefreshGList(gadget, window, requester, 1);
}

void OffGadget(struct Gadget *gadget, struct Window *window,
               struct Requester *requester)
{
   if(!gadget) return;
   gadget->Flags |= GADGDISABLED;
   if(edit.g == gadget) shim_gadget_deactivate(edit.w);
   RefreshGList(gadget, window, requester, 1);
}

/* ================================================================ */
/* String editing                                                    */
/* ================================================================ */
static void str_start(struct Window *w, struct Requester *req,
                      struct Gadget *g, int x)
{
   struct StringInfo *si = g->SpecialInfo;
   int gx, gy, gw, gh, len = str_len(si);

   if(edit.g && edit.g != g) shim_gadget_deactivate(edit.w);
   if(edit.g != g && si->UndoBuffer && si->Buffer)
      memcpy(si->UndoBuffer, si->Buffer, (size_t)si->MaxChars);
   si->UndoPos = si->BufferPos;
   edit.w = w; edit.req = req; edit.g = g;
   g->Flags |= SELECTED;
   g->Activation |= ACTIVEGADGET;
   if(x >= 0)
   {
      shim_gadget_box(w, req, g, &gx, &gy, &gw, &gh);
      render_string(w, req, g, shim_gadget_rp(w, req));  /* sets CLeft */
      si->BufferPos = (WORD)(si->DispPos + (x - gx - si->CLeft) / SHIM_FONT_W);
   }
   else
      si->BufferPos = (WORD)len;
   if(si->BufferPos > len) si->BufferPos = (WORD)len;
   if(si->BufferPos < 0) si->BufferPos = 0;
   shim_gadget_render(w, req, g);
}

static void str_finish(BOOL send)
{
   struct Window *w = edit.w;
   struct Requester *req = edit.req;
   struct Gadget *g = edit.g;
   struct StringInfo *si;

   if(!g) return;
   si = g->SpecialInfo;
   edit.g = NULL; edit.w = NULL; edit.req = NULL;
   g->Flags &= (UWORD)~SELECTED;
   g->Activation &= (UWORD)~ACTIVEGADGET;
   if(si && (g->Activation & LONGINT) && si->Buffer)
   {
      /* LongInt is 32 bits, as on the Amiga: clamp, do not wrap */
      long v = strtol((const char *)si->Buffer, NULL, 10);
      si->LongInt = v > 0x7FFFFFFFL ? 0x7FFFFFFF
                  : v < -0x7FFFFFFFL - 1 ? (LONG)(-0x7FFFFFFFL - 1) : (LONG)v;
   }
   if(shim_gadget_rp(w, req)) shim_gadget_render(w, req, g);
   if(send)
   {
      if(g->Activation & RELVERIFY) shim_idcmp(w, GADGETUP, 0, 0, g);
      if((g->Activation & ENDGADGET) && req) shim_end_request(req, w);
   }
}

void shim_gadget_deactivate(struct Window *w)
{
   if(edit.g && (!w || edit.w == w)) str_finish(FALSE);
}

BOOL ActivateGadget(struct Gadget *gadgets, struct Window *window,
                    struct Requester *requester)
{
   if(!gadgets || !window || gtype(gadgets) != STRGADGET ||
      (gadgets->Flags & GADGDISABLED) || !gadgets->SpecialInfo)
      return(FALSE);
   if(requester && !shim_req_of(requester)) return(FALSE);
   str_start(window, requester, gadgets, -1);
   return(TRUE);
}

BOOL shim_gadget_activate_string(struct Window *w, struct Requester *req,
                                 struct Gadget *g)
{
   return(ActivateGadget(g, w, req));
}

BOOL shim_gadget_key(UWORD rawkey, UBYTE ascii, UWORD qual)
{
   struct StringInfo *si;
   int len, i;
   BOOL amiga = (qual & (IEQUALIFIER_LCOMMAND | IEQUALIFIER_RCOMMAND)) != 0;

   if(!edit.g) return(FALSE);
   si = edit.g->SpecialInfo;
   if(rawkey & IECODE_UP_PREFIX) return(TRUE);
   len = str_len(si);
   if(amiga)
   {
      if(rawkey == 0x32)                                    /* Amiga-X */
      {
         si->Buffer[0] = 0;
         si->BufferPos = 0;
      }
      else if(rawkey == 0x10 && si->UndoBuffer)             /* Amiga-Q */
      {
         memcpy(si->Buffer, si->UndoBuffer, (size_t)si->MaxChars);
         si->BufferPos = si->UndoPos;
      }
      else
         return(FALSE);                      /* menu shortcuts, ... */
   }
   else if(rawkey == 0x4F)                                  /* left  */
      si->BufferPos = (qual & (IEQUALIFIER_LSHIFT | IEQUALIFIER_RSHIFT))
                      ? 0 : (WORD)(si->BufferPos - (si->BufferPos > 0));
   else if(rawkey == 0x4E)                                  /* right */
      si->BufferPos = (qual & (IEQUALIFIER_LSHIFT | IEQUALIFIER_RSHIFT))
                      ? (WORD)len : (WORD)(si->BufferPos + (si->BufferPos < len));
   else if(ascii == 13)
   {
      str_finish(TRUE);
      return(TRUE);
   }
   else if(ascii == 8)
   {
      if(si->BufferPos > 0)
      {
         for(i = si->BufferPos - 1; i < len; i++)
            si->Buffer[i] = si->Buffer[i + 1];
         si->BufferPos--;
      }
   }
   else if(ascii == 127)
   {
      for(i = si->BufferPos; i < len; i++) si->Buffer[i] = si->Buffer[i + 1];
   }
   else if(ascii >= 32 && ascii != 127 && !(ascii >= 128 && ascii < 160))
   {
      if((edit.g->Activation & LONGINT) &&
         !((ascii >= '0' && ascii <= '9') || ascii == '-' || ascii == '+'))
         return(TRUE);
      if(len < si->MaxChars - 1)
      {
         for(i = len + 1; i > si->BufferPos; i--)
            si->Buffer[i] = si->Buffer[i - 1];
         si->Buffer[si->BufferPos++] = ascii;
      }
   }
   else
      return(TRUE);                         /* other keys: swallowed */
   shim_gadget_render(edit.w, edit.req, edit.g);
   return(TRUE);
}

/* ================================================================ */
/* Pointer input                                                     */
/* ================================================================ */
BOOL shim_gadget_tracking(void)
{
   return(track.g != NULL);
}

void shim_gadget_forget(struct Gadget *g)
{
   if(track.g == g) track.g = NULL;
   if(edit.g == g) { edit.g = NULL; edit.w = NULL; edit.req = NULL; }
}

BOOL shim_gadget_press(struct Window *w, struct Requester *req, int x,
                       int y, UWORD qual)
{
   struct Gadget *g;
   (void)qual;

   local(req, &x, &y);
   for(g = req ? req->ReqGadget : w->FirstGadget; g; g = g->NextGadget)
   {
      if(!req && (g->GadgetType & REQGADGET)) continue;
      if(hit(w, req, g, x, y)) break;
   }
   if(edit.g && edit.g != g) str_finish(FALSE);
   if(!g) return(req != NULL);            /* a requester eats its clicks */
   if(g->Flags & GADGDISABLED) return(TRUE);

   switch(gtype(g))
   {
   case STRGADGET:
      if(!g->SpecialInfo) return(TRUE);
      str_start(w, req, g, x);
      if(g->Activation & GADGIMMEDIATE) shim_idcmp(w, GADGETDOWN, 0, 0, g);
      return(TRUE);

   case PROPGADGET:
   {
      struct PropInfo *pi = g->SpecialInfo;
      struct PropGeom  p;
      if(!pi) return(TRUE);
      prop_geom(w, req, g, &p);
      memset(&track, 0, sizeof(track));
      track.w = w; track.req = req; track.g = g; track.inside = 1;
      if(x >= p.kx && x < p.kx + p.kw && y >= p.ky && y < p.ky + p.kh)
      {
         track.knob = 1;
         track.grab_x = x - p.kx;
         track.grab_y = y - p.ky;
         pi->Flags |= KNOBHIT;
      }
      else
      {
         if(pi->Flags & FREEHORIZ)
            pi->HorizPot = step(pi->HorizPot, pi->HorizBody, x < p.kx ? -1 : 1);
         if(pi->Flags & FREEVERT)
            pi->VertPot = step(pi->VertPot, pi->VertBody, y < p.ky ? -1 : 1);
         shim_gadget_render(w, req, g);
      }
      g->Flags |= SELECTED;
      if(g->Activation & GADGIMMEDIATE) shim_idcmp(w, GADGETDOWN, 0, 0, g);
      return(TRUE);
   }

   default:                                           /* BOOLGADGET */
      memset(&track, 0, sizeof(track));
      track.w = w; track.req = req; track.g = g; track.inside = 1;
      if(g->Activation & TOGGLESELECT)
         set_selected(w, req, g, !(g->Flags & SELECTED));
      else
         set_selected(w, req, g, 1);
      if(g->Activation & GADGIMMEDIATE) shim_idcmp(w, GADGETDOWN, 0, 0, g);
      return(TRUE);
   }
}

void shim_gadget_move(int sx, int sy, UWORD qual)
{
   struct Gadget *g = track.g;
   int x, y, in;
   if(!g) return;
   x = sx - track.w->LeftEdge;
   y = sy - track.w->TopEdge;
   local(track.req, &x, &y);
   if(gtype(g) == PROPGADGET)
   {
      if(track.knob)
      {
         prop_drag(track.w, track.req, g, x - track.grab_x, y - track.grab_y);
         shim_gadget_render(track.w, track.req, g);
         if(g->Activation & FOLLOWMOUSE)
            shim_idcmp(track.w, MOUSEMOVE, 0, qual, g);
      }
      return;
   }
   in = hit(track.w, track.req, g, x, y);
   if(in != track.inside)
   {
      track.inside = in;
      if(!(g->Activation & TOGGLESELECT))
         set_selected(track.w, track.req, g, in);
   }
   if(g->Activation & FOLLOWMOUSE)
      shim_idcmp(track.w, MOUSEMOVE, 0, qual, g);
}

void shim_gadget_release(int sx, int sy, UWORD qual)
{
   struct Gadget    *g = track.g;
   struct Window    *w = track.w;
   struct Requester *req = track.req;
   int x, y, in;

   if(!g) return;
   track.g = NULL;
   x = sx - w->LeftEdge;
   y = sy - w->TopEdge;
   local(req, &x, &y);
   if(gtype(g) == PROPGADGET)
   {
      struct PropInfo *pi = g->SpecialInfo;
      pi->Flags &= (UWORD)~KNOBHIT;
      g->Flags &= (UWORD)~SELECTED;
      if(g->Activation & RELVERIFY) shim_idcmp(w, GADGETUP, 0, qual, g);
      return;
   }
   in = hit(w, req, g, x, y);
   if(!(g->Activation & TOGGLESELECT)) set_selected(w, req, g, 0);
   if(in && (g->Activation & RELVERIFY)) shim_idcmp(w, GADGETUP, 0, qual, g);
   if(in && (g->Activation & ENDGADGET) && req) shim_end_request(req, w);
}
