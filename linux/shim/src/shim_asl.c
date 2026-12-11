/* asl.library: the file requester (V36 calls and tags, V38 tag names).
 *
 * The requester is an Intuition window on the parent window's screen
 * (ASL_Window), or on ASLFR_Screen, a public screen, or the front
 * screen, laid out as the 2.0 one:
 *
 *    +- title (ASL_Hail) --------------------------------+
 *    | file list, drawers first and marked "(dir)"  | ^ |
 *    |   click a drawer to enter it, a file to pick |   |
 *    |   it; double-click a file (or Return) for OK | v |
 *    | [Pattern  #?          ]   (FILF_PATGAD only)      |
 *    | Drawer  [                                    ]    |
 *    | File    [                                    ]    |
 *    | [  OK  ]  [Volumes]  [Parent]  [ Cancel ]         |
 *    +---------------------------------------------------+
 *
 * Volumes lists the Linux root, the home directory, the current
 * directory and the AmigaDOS assigns the shim knows (AMIGA_ASSIGN_<NAME>
 * and the directories in AMIGA_ROOT; see linux/README). Drawer names are
 * AmigaDOS or Linux paths, as everywhere in the shim. Names starting
 * with '.' (Linux hidden files) are not listed.
 *
 * Keys: Return (no gadget active) is OK, Esc is Cancel, cursor up/down
 * and the mouse wheel scroll the list.
 *
 * With native windows (amiga_gtk.c) the desktop's file chooser is used
 * instead, starting in the same drawer; the drawer it returns is a
 * Linux path.
 *
 * Not provided: font and screen-mode requesters (AllocAslRequest()
 * returns NULL for them), multi-select (one file is returned, rf_NumArgs
 * 0), ASL_HookFunc (accepted, never called). Patterns (FILF_PATGAD)
 * know '#?', '*', '?' and '#c', case-insensitively; not '(a|b)', '~'
 * or '[a-z]'. */
#include <ctype.h>
#include <dirent.h>
#include <limits.h>
#include <stdarg.h>
#include <strings.h>
#include <sys/stat.h>
#include <unistd.h>
#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/graphics.h>
#include <clib/asl_protos.h>
#include "shim_internal.h"
#include "shim_dos_internal.h"

#define NAME_MAX_ASL  256          /* file name and pattern buffers     */
#define DIR_MAX_ASL   1024         /* drawer buffer                     */

struct AslFR {
   struct FileRequester fr;        /* first: the APTR handed out        */
   char  *hail, *oktext, *canceltext, *pubname;
   struct Window *window;
   struct Screen *screen;
   WORD   left, top, width, height; /* -1: not given                    */
   ULONG  flags1, flags2;
   BOOL   rejecticons;
   char   file[NAME_MAX_ASL];
   char   dir[DIR_MAX_ASL];
   char   pat[NAME_MAX_ASL];
};

/* ================================================================ */
/* Tags                                                              */
/* ================================================================ */
static struct TagItem *next_tag(struct TagItem **list)
{
   struct TagItem *t;
   while((t = *list) != NULL)
   {
      switch(t->ti_Tag)
      {
      case TAG_DONE:   *list = NULL; return(NULL);
      case TAG_MORE:   *list = (struct TagItem *)t->ti_Data; continue;
      case TAG_IGNORE: *list = t + 1; continue;
      case TAG_SKIP:   *list = t + 1 + t->ti_Data; continue;
      default:         *list = t + 1; return(t);
      }
   }
   return(NULL);
}

static void set_str(char **dst, const char *src)
{
   free(*dst);
   *dst = src ? strdup(src) : NULL;
}

static void copy_buf(char *dst, size_t size, const char *src)
{
   snprintf(dst, size, "%s", src ? src : "");
}

static void apply_tags(struct AslFR *r, struct TagItem *list)
{
   struct TagItem *t;
   while((t = next_tag(&list)) != NULL)
   {
      uintptr_t d = t->ti_Data;
      switch(t->ti_Tag)
      {
      case ASL_Hail:       set_str(&r->hail, (const char *)d); break;
      case ASL_OKText:     set_str(&r->oktext, (const char *)d); break;
      case ASL_CancelText: set_str(&r->canceltext, (const char *)d); break;
      case ASL_Window:     r->window = (struct Window *)d; break;
      case ASLFR_Screen:   r->screen = (struct Screen *)d; break;
      case ASLFR_PubScreenName: set_str(&r->pubname, (const char *)d); break;
      case ASL_LeftEdge:   r->left   = (WORD)d; break;
      case ASL_TopEdge:    r->top    = (WORD)d; break;
      case ASL_Width:      r->width  = (WORD)d; break;
      case ASL_Height:     r->height = (WORD)d; break;
      case ASL_File:       copy_buf(r->file, sizeof(r->file), (char *)d); break;
      case ASL_Dir:        copy_buf(r->dir, sizeof(r->dir), (char *)d); break;
      case ASL_Pattern:    copy_buf(r->pat, sizeof(r->pat), (char *)d); break;
      case ASL_FuncFlags:  r->flags1 = (ULONG)d; break;
      case ASL_ExtFlags1:  r->flags2 = (ULONG)d; break;
      case ASLFR_DoSaveMode:
         r->flags1 = d ? r->flags1 | FILF_SAVE : r->flags1 & ~FILF_SAVE; break;
      case ASLFR_DoPatterns:
         r->flags1 = d ? r->flags1 | FILF_PATGAD : r->flags1 & ~FILF_PATGAD;
         break;
      case ASLFR_DrawersOnly:
         r->flags2 = d ? r->flags2 | FIL1F_NOFILES : r->flags2 & ~FIL1F_NOFILES;
         break;
      case ASLFR_RejectIcons: r->rejecticons = d != 0; break;
      default: break;                 /* HookFunc, font tags, ...        */
      }
   }
}

/* Tags whose data is a pointer, for the varargs forms */
static int pointer_tag(ULONG tag)
{
   switch(tag)
   {
   case ASL_Hail: case ASL_Window: case ASL_HookFunc: case ASL_File:
   case ASL_Dir: case ASL_Pattern: case ASL_OKText: case ASL_CancelText:
   case ASL_ModeList: case ASLFR_Screen: case ASLFR_PubScreenName:
   case TAG_MORE:
      return(1);
   default:
      return(0);
   }
}

#define MAXTAGS 64
static void collect_tags(struct TagItem *tags, ULONG tag, va_list ap)
{
   int n = 0;
   while(tag != TAG_DONE && n < MAXTAGS - 1)
   {
      tags[n].ti_Tag  = tag;
      tags[n].ti_Data = pointer_tag(tag) ? va_arg(ap, uintptr_t)
                                         : va_arg(ap, ULONG);
      n++;
      if(tag == TAG_MORE) return;
      tag = va_arg(ap, ULONG);
   }
   if(n == MAXTAGS - 1) fprintf(stderr, "asl.library: too many tags\n");
   tags[n].ti_Tag  = TAG_DONE;
   tags[n].ti_Data = 0;
}

/* ================================================================ */
/* Allocation                                                        */
/* ================================================================ */
APTR AllocAslRequest(ULONG reqType, struct TagItem *tagList)
{
   struct AslFR *r;
   if(reqType != ASL_FileRequest) return(NULL);
   if(!(r = calloc(1, sizeof(*r)))) return(NULL);
   r->left = r->top = r->width = r->height = -1;
   strcpy(r->pat, "#?");
   r->fr.rf_File = (STRPTR)r->file;
   r->fr.rf_Dir  = (STRPTR)r->dir;
   r->fr.rf_Pat  = (STRPTR)r->pat;
   apply_tags(r, tagList);
   return(r);
}

APTR AllocAslRequestTags(ULONG reqType, ULONG tag1, ...)
{
   struct TagItem tags[MAXTAGS];
   va_list ap;
   va_start(ap, tag1);
   collect_tags(tags, tag1, ap);
   va_end(ap);
   return(AllocAslRequest(reqType, tags));
}

void FreeAslRequest(APTR requester)
{
   struct AslFR *r = requester;
   if(!r) return;
   free(r->hail); free(r->oktext); free(r->canceltext); free(r->pubname);
   free(r);
}

struct FileRequester *AllocFileRequest(void)
{
   return(AllocAslRequest(ASL_FileRequest, NULL));
}

void FreeFileRequest(struct FileRequester *fileReq)
{
   FreeAslRequest(fileReq);
}

/* ================================================================ */
/* Names                                                             */
/* ================================================================ */
/* The end of the group that starts at p ('('): the matching ')', or
 * NULL */
static const char *group_end(const char *p)
{
   int depth = 0;
   for(; *p; p++)
      if(*p == '(') depth++;
      else if(*p == ')' && --depth == 0) return(p);
   return(NULL);
}

/* AmigaDOS pattern, case-insensitive: #? and * any run, ? one
 * character, #c any run of c, (a|b|...) any one of the alternatives;
 * everything else literal. */
static int pat_match(const char *p, const char *s)
{
   for(;;)
   {
      if(!*p) return(!*s);
      if(*p == '(')
      {
         /* Each alternative, followed by the rest of the pattern */
         const char *end = group_end(p), *alt, *q;
         char        buf[2 * NAME_MAX_ASL];
         int         depth = 0;

         if(!end) goto literal;
         for(alt = q = p + 1; q <= end; q++)
         {
            if(*q == '(') depth++;
            else if(*q == ')' && depth) depth--;
            else if(!depth && (*q == '|' || q == end))
            {
               if((size_t)(q - alt) + strlen(end + 1) < sizeof(buf))
               {
                  memcpy(buf, alt, (size_t)(q - alt));
                  strcpy(buf + (q - alt), end + 1);
                  if(pat_match(buf, s)) return(1);
               }
               alt = q + 1;
            }
         }
         return(0);
      }
      if((p[0] == '#' && p[1] == '?') || p[0] == '*')
      {
         p += p[0] == '*' ? 1 : 2;
         for(;; s++)
         {
            if(pat_match(p, s)) return(1);
            if(!*s) return(0);
         }
      }
      if(p[0] == '#' && p[1])
      {
         char c = p[1];
         p += 2;
         for(;; s++)
         {
            if(pat_match(p, s)) return(1);
            if(!*s || tolower((unsigned char)*s) != tolower((unsigned char)c))
               return(0);
         }
      }
   literal:
      if(!*s) return(0);
      if(*p != '?' && tolower((unsigned char)*p) != tolower((unsigned char)*s))
         return(0);
      p++; s++;
   }
}

int shim_pattern_match(const char *pattern, const char *name)
{
   return(pat_match(pattern, name));
}

/* dir + name, AmigaDOS style */
static void join(char *out, size_t size, const char *dir, const char *name)
{
   size_t n = strlen(dir);
   if(!n)
      copy_buf(out, size, name);
   else
      snprintf(out, size, "%s%s%s", dir,
               (dir[n - 1] == ':' || dir[n - 1] == '/') ? "" : "/", name);
}

/* The host directory a drawer name refers to */
static int host_dir(const char *dir, char *host, size_t size)
{
   if(!*dir) { copy_buf(host, size, "."); return(1); }
   return(shim_dos_hostpath(dir, host, size, 0) == SHIM_PATH_FILE);
}

/* The parent of a drawer: textually where that is clear, else through
 * the absolute host path. */
static void parent_of(const char *dir, char *out, size_t size)
{
   char  buf[DIR_MAX_ASL], host[PATH_MAX], real[PATH_MAX];
   char *slash, *colon, *last;
   size_t n;

   copy_buf(buf, sizeof(buf), dir);
   n = strlen(buf);
   while(n > 1 && buf[n - 1] == '/') buf[--n] = '\0';
   last = strrchr(buf, '/');
   last = last ? last + 1 : strchr(buf, ':') ? strchr(buf, ':') + 1 : buf;
   if(n && buf[n - 1] != ':' && strcmp(last, ".") && strcmp(last, ".."))
   {
      slash = strrchr(buf, '/');
      colon = strchr(buf, ':');
      if(slash == buf) { copy_buf(out, size, "/"); return; }
      if(slash) { *slash = '\0'; copy_buf(out, size, buf); return; }
      if(colon) { colon[1] = '\0'; copy_buf(out, size, buf); return; }
      copy_buf(out, size, "");                  /* "data" -> current dir */
      return;
   }
   /* "", "NAME:", "x/..": go through the host path */
   if(!host_dir(buf, host, sizeof(host)) || !realpath(host, real))
   {
      copy_buf(out, size, dir);
      return;
   }
   if((slash = strrchr(real, '/')) == real) real[1] = '\0';
   else if(slash) *slash = '\0';
   copy_buf(out, size, real);
}

/* ================================================================ */
/* The list                                                          */
/* ================================================================ */
struct Entry { char *name; int dir; };

struct EntryList {
   struct Entry *e;
   int  n, cap;
   int  volumes;                      /* showing Volumes                 */
};

static void list_clear(struct EntryList *l)
{
   int i;
   for(i = 0; i < l->n; i++) free(l->e[i].name);
   l->n = 0;
}

static void list_add(struct EntryList *l, const char *name, int dir)
{
   if(l->n == l->cap)
   {
      int cap = l->cap ? l->cap * 2 : 64;
      struct Entry *e = realloc(l->e, (size_t)cap * sizeof(*e));
      if(!e) return;
      l->e = e; l->cap = cap;
   }
   if(!(l->e[l->n].name = strdup(name))) return;
   l->e[l->n].dir = dir;
   l->n++;
}

static int entry_cmp(const void *a, const void *b)
{
   const struct Entry *x = a, *y = b;
   if(x->dir != y->dir) return(y->dir - x->dir);       /* drawers first */
   return(strcasecmp(x->name, y->name));
}

static void scan(struct AslFR *r, struct EntryList *l, const char *dir)
{
   char host[PATH_MAX];
   DIR *d;
   struct dirent *de;
   int  usepat = (r->flags1 & FILF_PATGAD) && r->pat[0];

   list_clear(l);
   l->volumes = 0;
   if(!host_dir(dir, host, sizeof(host)) || !(d = opendir(host))) return;
   while((de = readdir(d)) != NULL)
   {
      struct stat st;
      int isdir;
      size_t n = strlen(de->d_name);
      if(de->d_name[0] == '.') continue;
      if(de->d_type == DT_DIR) isdir = 1;
      else if(de->d_type == DT_REG) isdir = 0;
      else isdir = !fstatat(dirfd(d), de->d_name, &st, 0) && S_ISDIR(st.st_mode);
      if(!isdir && (r->flags2 & FIL1F_NOFILES)) continue;
      if(!isdir && r->rejecticons && n > 5 &&
         !strcasecmp(de->d_name + n - 5, ".info")) continue;
      if(usepat && (!isdir || (r->flags2 & FIL1F_MATCHDIRS)) &&
         !pat_match(r->pat, de->d_name)) continue;
      list_add(l, de->d_name, isdir);
   }
   closedir(d);
   qsort(l->e, (size_t)l->n, sizeof(*l->e), entry_cmp);
}

static int volume_cmp(const void *a, const void *b)
{
   return(strcasecmp(((const struct Entry *)a)->name,
                     ((const struct Entry *)b)->name));
}

static void scan_volumes(struct EntryList *l)
{
   extern char **environ;
   char  buf[PATH_MAX], **e;
   const char *home = getenv("HOME"), *root = getenv("AMIGA_ROOT");
   DIR  *d;
   struct dirent *de;
   int   first;

   list_clear(l);
   l->volumes = 1;
   list_add(l, "/", 1);
   if(home && *home) list_add(l, home, 1);
   if(getcwd(buf, sizeof(buf))) list_add(l, buf, 1);
   first = l->n;
   for(e = environ; *e; e++)
      if(!strncmp(*e, "AMIGA_ASSIGN_", 13))
      {
         const char *eq = strchr(*e, '=');
         if(!eq || eq == *e + 13) continue;
         snprintf(buf, sizeof(buf), "%.*s:", (int)(eq - *e - 13), *e + 13);
         list_add(l, buf, 1);
      }
   if(!root || !*root)
   {
      snprintf(buf, sizeof(buf), "%s/.config/amiga", home ? home : "");
      root = buf;
   }
   if((d = opendir(root)) != NULL)
   {
      char name[NAME_MAX_ASL + 2];
      while((de = readdir(d)) != NULL)
      {
         struct stat st;
         int i, dup = 0;
         if(de->d_name[0] == '.') continue;
         if(fstatat(dirfd(d), de->d_name, &st, 0) || !S_ISDIR(st.st_mode))
            continue;
         snprintf(name, sizeof(name), "%s:", de->d_name);
         for(i = first; i < l->n; i++)
            if(!strcasecmp(l->e[i].name, name)) dup = 1;
         if(!dup) list_add(l, name, 1);
      }
      closedir(d);
   }
   qsort(l->e + first, (size_t)(l->n - first), sizeof(*l->e), volume_cmp);
}

/* ================================================================ */
/* The requester window                                              */
/* ================================================================ */
enum { G_PROP = 1, G_PAT, G_DRAWER, G_FILE, G_OK, G_VOLUMES, G_PARENT,
       G_CANCEL, NGAD = 8 };

#define ROW_H    9
#define BTN_H    14
#define STR_H    10
#define LABEL_W  (7 * SHIM_FONT_W)

struct UI {
   struct AslFR    *r;
   struct Window   *w;
   struct ShimScreen *ss;
   struct Gadget    g[NGAD];
   struct StringInfo si_pat, si_dir, si_file;
   struct PropInfo  pi;
   struct Image     knob;
   char  pat[NAME_MAX_ASL], dir[DIR_MAX_ASL], file[NAME_MAX_ASL];
   char  undo[DIR_MAX_ASL];
   const char *btext[4];
   struct EntryList list;
   int   lx, ly, lw, rows;            /* list area, window coordinates  */
   int   top, sel;
   ULONG click_s, click_m;
   int   click_i;
};

static struct ShimScreen *shim_screen(struct Screen *s)
{
   struct ShimScreen *ss;
   for(ss = shim_screens; ss; ss = ss->next)
      if(&ss->screen == s) return(ss);
   return(NULL);
}

static int pen(struct UI *u, int which) { return(shim_pen(u->ss, which)); }

static void frame(struct RastPort *rp, int x0, int y0, int x1, int y1,
                  int light, int dark)
{
   SetAPen(rp, (UBYTE)light);
   Move(rp, x0, y1); Draw(rp, x0, y0); Draw(rp, x1, y0);
   SetAPen(rp, (UBYTE)dark);
   Draw(rp, x1, y1); Draw(rp, x0 + 1, y1);
}

static void text_at(struct RastPort *rp, int x, int y, const char *s, int n,
                    int fg, int bg)
{
   SetAPen(rp, (UBYTE)fg);
   SetBPen(rp, (UBYTE)bg);
   SetDrMd(rp, JAM2);
   Move(rp, x, y + SHIM_FONT_BASELINE);
   Text(rp, (STRPTR)s, n);
}

static void update_prop(struct UI *u)
{
   int n = u->list.n, rows = u->rows;
   ULONG body = n > rows ? (ULONG)MAXBODY * (ULONG)rows / (ULONG)n : MAXBODY;
   ULONG pot  = n > rows ? (ULONG)MAXPOT * (ULONG)u->top / (ULONG)(n - rows) : 0;
   NewModifyProp(&u->g[G_PROP - 1], u->w, NULL, AUTOKNOB | FREEVERT,
                 0, pot, MAXBODY, body, 1);
}

static void draw_list(struct UI *u)
{
   struct RastPort *rp = u->w->RPort;
   int cols = u->lw / SHIM_FONT_W, i;
   for(i = 0; i < u->rows; i++)
   {
      int k = u->top + i, y = u->ly + i * ROW_H;
      int fg = pen(u, SHIM_TEXTPEN), bg = pen(u, SHIM_BACKGROUNDPEN);
      char line[512];
      SetAPen(rp, (UBYTE)bg);
      if(k == u->sel)
      {
         fg = pen(u, SHIM_FILLTEXTPEN);
         bg = pen(u, SHIM_FILLPEN);
         SetAPen(rp, (UBYTE)bg);
      }
      RectFill(rp, u->lx, y, u->lx + u->lw - 1, y + ROW_H - 1);
      if(k >= u->list.n) continue;
      if(u->list.e[k].dir && !u->list.volumes)
      {
         const char *tag = "(dir)";
         int room = cols - (int)strlen(tag) - 1;
         snprintf(line, sizeof(line), "%-*.*s %s", room < 0 ? 0 : room,
                  room < 0 ? 0 : room, u->list.e[k].name, tag);
         if(k != u->sel) fg = pen(u, SHIM_HIGHLIGHTTEXTPEN);
      }
      else
         snprintf(line, sizeof(line), "%.*s", cols, u->list.e[k].name);
      text_at(rp, u->lx + 1, y + 1, line, (int)strlen(line), fg, bg);
   }
}

static void set_top(struct UI *u, int top, int prop)
{
   int max = u->list.n - u->rows;
   if(max < 0) max = 0;
   if(top > max) top = max;
   if(top < 0) top = 0;
   if(top == u->top && !prop) return;
   u->top = top;
   draw_list(u);
   if(prop) update_prop(u);
}

static void refresh_string(struct UI *u, int id)
{
   RefreshGList(&u->g[id - 1], u->w, NULL, 1);
}

static void show_dir(struct UI *u)
{
   scan(u->r, &u->list, u->dir);
   u->top = 0; u->sel = -1; u->click_i = -1;
   draw_list(u);
   update_prop(u);
   u->si_dir.BufferPos = (WORD)strlen(u->dir);    /* show its end      */
   u->si_dir.DispPos = 0;
   refresh_string(u, G_DRAWER);
}

static void show_volumes(struct UI *u)
{
   scan_volumes(&u->list);
   u->top = 0; u->sel = -1; u->click_i = -1;
   draw_list(u);
   update_prop(u);
}

static void init_string(struct Gadget *g, struct StringInfo *si, char *buf,
                        int max, char *undo, int x, int y, int w, int id)
{
   si->Buffer    = (UBYTE *)buf;
   si->UndoBuffer = (UBYTE *)undo;
   si->MaxChars  = (WORD)max;
   g->LeftEdge = (WORD)x; g->TopEdge = (WORD)y;
   g->Width = (WORD)w; g->Height = SHIM_FONT_H;
   g->Flags = GADGHCOMP;
   g->Activation = RELVERIFY;
   g->GadgetType = STRGADGET;
   g->SpecialInfo = si;
   g->GadgetID = (UWORD)id;
}

/* Lay the window out: gadgets, frames and labels */
static void layout(struct UI *u)
{
   struct Window *w = u->w;
   struct RastPort *rp = w->RPort;
   int bl = w->BorderLeft, br = w->BorderRight, bb = w->BorderBottom;
   int x0 = bl + 6, x1 = w->Width - br - 7;
   int y = w->Height - bb - 4 - BTN_H, by = y, i, nbtn = 4, slot;
   int sx = x0 + LABEL_W, sw = x1 - 2 - sx;
   int strings_top;

   memset(u->g, 0, sizeof(u->g));
   /* buttons */
   slot = (x1 - x0 + 1) / nbtn;
   for(i = 0; i < nbtn; i++)
   {
      struct Gadget *g = &u->g[G_OK - 1 + i];
      int len = (int)strlen(u->btext[i]), bw = len * SHIM_FONT_W + 16;
      if(bw > slot - 4) bw = slot - 4;
      g->LeftEdge = (WORD)(i == 0 ? x0 : i == nbtn - 1 ? x1 - bw + 1
                                : x0 + slot * i + (slot - bw) / 2);
      g->TopEdge = (WORD)by;
      g->Width = (WORD)bw; g->Height = BTN_H;
      g->Flags = GADGHCOMP;
      g->Activation = RELVERIFY;
      g->GadgetType = BOOLGADGET;
      g->GadgetID = (UWORD)(G_OK + i);
   }
   /* strings, bottom up */
   y = by - 6 - STR_H;
   init_string(&u->g[G_FILE - 1], &u->si_file, u->file, NAME_MAX_ASL,
               u->undo, sx + 2, y + 1, sw - 2, G_FILE);
   y -= STR_H + 4;
   init_string(&u->g[G_DRAWER - 1], &u->si_dir, u->dir, DIR_MAX_ASL,
               u->undo, sx + 2, y + 1, sw - 2, G_DRAWER);
   strings_top = y;
   if(u->r->flags1 & FILF_PATGAD)
   {
      y -= STR_H + 4;
      init_string(&u->g[G_PAT - 1], &u->si_pat, u->pat, NAME_MAX_ASL,
                  u->undo, sx + 2, y + 1, sw - 2, G_PAT);
      strings_top = y;
   }
   /* list and its scroller */
   u->lx = x0 + 2;
   u->ly = w->BorderTop + 4;
   u->lw = x1 - 18 - u->lx;
   u->rows = (strings_top - 6 - u->ly) / ROW_H;
   if(u->rows < 1) u->rows = 1;
   {
      struct Gadget *g = &u->g[G_PROP - 1];
      u->pi.Flags = AUTOKNOB | FREEVERT;
      u->pi.VertBody = MAXBODY;
      g->LeftEdge = (WORD)(x1 - 13); g->TopEdge = (WORD)(u->ly - 1);
      g->Width = 14; g->Height = (WORD)(u->rows * ROW_H + 2);
      g->Flags = GADGHNONE;
      g->Activation = GADGIMMEDIATE | RELVERIFY | FOLLOWMOUSE;
      g->GadgetType = PROPGADGET;
      g->GadgetRender = &u->knob;
      g->SpecialInfo = &u->pi;
      g->GadgetID = G_PROP;
   }

   /* background, frames, labels */
   SetAPen(rp, (UBYTE)pen(u, SHIM_BACKGROUNDPEN));
   RectFill(rp, bl, w->BorderTop, w->Width - br - 1, w->Height - bb - 1);
   frame(rp, u->lx - 2, u->ly - 2, u->lx + u->lw + 1, u->ly + u->rows * ROW_H + 1,
         pen(u, SHIM_SHADOWPEN), pen(u, SHIM_SHINEPEN));
   for(i = G_PAT; i <= G_FILE; i++)
   {
      static const char *label[] = { "Pattern", "Drawer", "File" };
      struct Gadget *g = &u->g[i - 1];
      if(!g->GadgetType) continue;
      frame(rp, g->LeftEdge - 2, g->TopEdge - 2, g->LeftEdge + g->Width + 1,
            g->TopEdge + g->Height + 1, pen(u, SHIM_SHADOWPEN),
            pen(u, SHIM_SHINEPEN));
      text_at(rp, x0, g->TopEdge, label[i - G_PAT],
              (int)strlen(label[i - G_PAT]), pen(u, SHIM_TEXTPEN),
              pen(u, SHIM_BACKGROUNDPEN));
   }
   for(i = 0; i < nbtn; i++)
   {
      struct Gadget *g = &u->g[G_OK - 1 + i];
      int len = (int)strlen(u->btext[i]), cols = (g->Width - 4) / SHIM_FONT_W;
      if(len > cols) len = cols;
      frame(rp, g->LeftEdge, g->TopEdge, g->LeftEdge + g->Width - 1,
            g->TopEdge + g->Height - 1, pen(u, SHIM_SHINEPEN),
            pen(u, SHIM_SHADOWPEN));
      text_at(rp, g->LeftEdge + (g->Width - len * SHIM_FONT_W) / 2,
              g->TopEdge + (g->Height - SHIM_FONT_H) / 2, u->btext[i], len,
              pen(u, SHIM_TEXTPEN), pen(u, SHIM_BACKGROUNDPEN));
   }
   /* gadgets in use, linked, then added */
   {
      struct Gadget *first = NULL, *prev = NULL;
      for(i = 0; i < NGAD; i++)
      {
         if(!u->g[i].GadgetType) continue;
         if(prev) prev->NextGadget = &u->g[i];
         else first = &u->g[i];
         prev = &u->g[i];
      }
      AddGList(w, first, (UWORD)-1, -1, NULL);
   }
   RefreshGList(w->FirstGadget, w, NULL, -1);
}

/* Which list row (absolute entry index) is at window (x, y), or -1 */
static int row_at(struct UI *u, int x, int y)
{
   int i;
   if(x < u->lx || x >= u->lx + u->lw || y < u->ly ||
      y >= u->ly + u->rows * ROW_H) return(-1);
   i = u->top + (y - u->ly) / ROW_H;
   return(i < u->list.n ? i : -1);
}

/* A click in the list. Returns TRUE for "OK" (double-click on a file). */
static BOOL list_click(struct UI *u, int i, ULONG secs, ULONG micros)
{
   struct Entry *e = &u->list.e[i];
   if(u->list.volumes)
   {
      copy_buf(u->dir, sizeof(u->dir), e->name);
      show_dir(u);
      return(FALSE);
   }
   if(e->dir)
   {
      char d[DIR_MAX_ASL];
      join(d, sizeof(d), u->dir, e->name);
      copy_buf(u->dir, sizeof(u->dir), d);
      show_dir(u);
      return(FALSE);
   }
   if(i == u->click_i && DoubleClick(u->click_s, u->click_m, secs, micros))
      return(TRUE);
   u->click_i = i; u->click_s = secs; u->click_m = micros;
   u->sel = i;
   copy_buf(u->file, sizeof(u->file), e->name);
   u->si_file.BufferPos = u->si_file.DispPos = 0;
   refresh_string(u, G_FILE);
   draw_list(u);
   return(FALSE);
}

/* Does s contain w, case ignored? */
static int has_word(const char *s, const char *w)
{
   size_t n = strlen(w);
   for(; *s; s++)
      if(!strncasecmp(s, w, n)) return(1);
   return(0);
}

static int run(struct AslFR *r)
{
   struct UI u;
   struct Screen *scr = NULL;
   struct Screen *locked = NULL;
   int ww, wh, result = -1;

   if(shim_native())
   {
      /* The desktop's own file chooser. Its Open layout cannot name a file
         that is not there yet, so a request for a file to write is shown
         as a Save one: in save mode, or one whose title says so (AMPlot
         asks for every file the same way: "Save Data File", "PostScript
         Plot File"). Its "Select" button is then "Save". */
      static const char *const writes[] = { "save", "write", "export",
                                            "output", "plot file", NULL };
      char dir[DIR_MAX_ASL], file[NAME_MAX_ASL];
      BOOL ok = FALSE, save = (r->flags1 & FILF_SAVE) != 0;
      const char *oktext = r->oktext;
      int  i;
      for(i = 0; !save && r->hail && writes[i]; i++)
         if(has_word(r->hail, writes[i])) save = TRUE;
      if(save && !(r->flags1 & FILF_SAVE) && oktext &&
         !strcasecmp(oktext, "Select"))
         oktext = NULL;
      if(!host_dir(r->dir, dir, sizeof(dir)))
         copy_buf(dir, sizeof(dir), ".");
      copy_buf(file, sizeof(file), r->file);
      if(shim_native_file_request(r->window,
                                  r->hail ? r->hail : "Select a file",
                                  oktext, save,
                                  (r->flags2 & FIL1F_NOFILES) != 0,
                                  dir, sizeof(dir), file, sizeof(file),
                                  r->pat[0] ? r->pat : NULL, &ok))
      {
         if(ok)
         {
            copy_buf(r->dir, sizeof(r->dir), dir);
            copy_buf(r->file, sizeof(r->file), file);
         }
         if(r->window) ActivateWindow(r->window);
         return(ok ? 1 : 0);
      }
   }

   memset(&u, 0, sizeof(u));
   u.r = r;
   u.sel = u.click_i = -1;
   copy_buf(u.pat, sizeof(u.pat), r->pat);
   copy_buf(u.dir, sizeof(u.dir), r->dir);
   copy_buf(u.file, sizeof(u.file), r->file);
   u.btext[0] = r->oktext ? r->oktext : (r->flags1 & FILF_SAVE) ? "Save" : "OK";
   u.btext[1] = "Volumes";
   u.btext[2] = "Parent";
   u.btext[3] = r->canceltext ? r->canceltext : "Cancel";

   if(r->window) scr = r->window->WScreen;
   else if(r->screen) scr = r->screen;
   else if(r->pubname) scr = locked = LockPubScreen((CONST_STRPTR)r->pubname);
   if(!scr && shim_front_screen()) scr = &shim_front_screen()->screen;
   if(!scr) scr = locked = LockPubScreen(NULL);
   if(!scr || !(u.ss = shim_screen(scr)))
   {
      if(locked) UnlockPubScreen(NULL, locked);
      return(0);
   }

   ww = r->width > 0 ? r->width : 320;
   wh = r->height > 0 ? r->height : scr->Height - 16 < 200 ? scr->Height - 16
                                                          : 200;
   if(ww < 240) ww = 240;
   if(wh < 120) wh = 120;
   if(ww > scr->Width)  ww = scr->Width;
   if(wh > scr->Height) wh = scr->Height;
   {
      int left = r->left, top = r->top;
      if(left < 0)
         left = r->window ? r->window->LeftEdge + (r->window->Width - ww) / 2
                          : (scr->Width - ww) / 2;
      if(top < 0)
         top = r->window ? r->window->TopEdge + (r->window->Height - wh) / 2
                         : (scr->Height - wh) / 2;
      if(left + ww > scr->Width)  left = scr->Width - ww;
      if(top + wh > scr->Height)  top = scr->Height - wh;
      if(left < 0) left = 0;
      if(top < 0)  top = 0;
      u.w = OpenWindowTags(NULL, WA_CustomScreen, (uintptr_t)scr,
               WA_Left, left, WA_Top, top, WA_Width, ww, WA_Height, wh,
               WA_Title, (uintptr_t)(r->hail ? r->hail : "Select a file"),
               WA_DragBar, TRUE, WA_Activate, TRUE, WA_RMBTrap, TRUE,
               WA_SmartRefresh, TRUE, WA_NoCareRefresh, TRUE,
               WA_IDCMP, GADGETUP | GADGETDOWN | MOUSEBUTTONS | MOUSEMOVE |
                         RAWKEY,
               TAG_DONE);
   }
   if(!u.w)
   {
      if(locked) UnlockPubScreen(NULL, locked);
      return(0);
   }
   layout(&u);
   show_dir(&u);
   ActivateGadget(&u.g[G_FILE - 1], u.w, NULL);

   while(result < 0)
   {
      struct IntuiMessage *m;
      Wait(1UL << u.w->UserPort->mp_SigBit);
      while(result < 0 &&
            (m = (struct IntuiMessage *)GetMsg(u.w->UserPort)) != NULL)
      {
         ULONG cls = m->Class, secs = m->Seconds, micros = m->Micros;
         UWORD code = m->Code;
         WORD  mx = m->MouseX, my = m->MouseY;
         struct Gadget *g = m->IAddress;
         int   id = (cls == GADGETUP || cls == GADGETDOWN ||
                     (cls == MOUSEMOVE && g)) && g ? g->GadgetID : 0;
         ReplyMsg(&m->ExecMessage);

         switch(id)
         {
         case G_PROP:
            if(u.list.n > u.rows)
               set_top(&u, (int)(((ULONG)u.pi.VertPot * (ULONG)(u.list.n - u.rows)
                                  + MAXPOT / 2) / MAXPOT), 0);
            continue;
         case G_OK:      result = 1; continue;
         case G_CANCEL:  result = 0; continue;
         case G_VOLUMES: show_volumes(&u); continue;
         case G_PARENT:
         {
            char p[DIR_MAX_ASL];
            parent_of(u.dir, p, sizeof(p));
            copy_buf(u.dir, sizeof(u.dir), p);
            show_dir(&u);
            continue;
         }
         case G_DRAWER:
         case G_PAT:
            if(id == G_PAT) copy_buf(r->pat, sizeof(r->pat), u.pat);
            show_dir(&u);
            ActivateGadget(&u.g[G_FILE - 1], u.w, NULL);
            continue;
         case G_FILE:
            result = 1;                          /* Return in File       */
            continue;
         default:
            break;
         }
         if(cls == MOUSEBUTTONS && code == SELECTDOWN)
         {
            int i = row_at(&u, mx, my);
            if(i >= 0 && list_click(&u, i, secs, micros)) result = 1;
         }
         else if(cls == RAWKEY && !(code & IECODE_UP_PREFIX))
         {
            switch(code)
            {
            case 0x45: result = 0; break;                     /* Esc     */
            case 0x44: case 0x43: result = 1; break;          /* Return  */
            case 0x4C: case 0x7A: set_top(&u, u.top - (code == 0x7A ? 3 : 1), 1);
                       break;                                 /* up      */
            case 0x4D: case 0x7B: set_top(&u, u.top + (code == 0x7B ? 3 : 1), 1);
                       break;                                 /* down    */
            default: break;
            }
         }
      }
   }

   if(result == 1)
   {
      copy_buf(r->dir, sizeof(r->dir), u.dir);
      copy_buf(r->file, sizeof(r->file), u.file);
      copy_buf(r->pat, sizeof(r->pat), u.pat);
   }
   r->fr.rf_LeftEdge = u.w->LeftEdge;  r->fr.rf_TopEdge = u.w->TopEdge;
   r->fr.rf_Width    = u.w->Width;     r->fr.rf_Height  = u.w->Height;
   r->left = u.w->LeftEdge;  r->top = u.w->TopEdge;   /* next time here  */
   CloseWindow(u.w);
   list_clear(&u.list);
   free(u.list.e);
   if(r->window) ActivateWindow(r->window);
   if(locked) UnlockPubScreen(NULL, locked);
   return(result);
}

BOOL AslRequest(APTR requester, struct TagItem *tagList)
{
   struct AslFR *r = requester;
   if(!r) return(FALSE);
   apply_tags(r, tagList);
   r->fr.rf_NumArgs = 0;
   r->fr.rf_ArgList = NULL;
   return(run(r) == 1);
}

BOOL AslRequestTags(APTR requester, ULONG tag1, ...)
{
   struct TagItem tags[MAXTAGS];
   va_list ap;
   va_start(ap, tag1);
   collect_tags(tags, tag1, ap);
   va_end(ap);
   return(AslRequest(requester, tags));
}

BOOL RequestFile(struct FileRequester *fileReq)
{
   return(AslRequest(fileReq, NULL));
}
