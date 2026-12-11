/* ARexx for the shim, with macros in Rexx (on Regina REXX) or Lua.
 *
 * With Regina, Lua or both (SHIM_HAVE_AREXX; SHIM_HAVE_REGINA,
 * SHIM_HAVE_LUA: linux/CMakeLists.txt), this is what ARexx was to an
 * Amiga program:
 *
 *   rexxsyslib.library  opens (shim_exec.c). Messages, argstrings,
 *                       IsRexxMsg(), ErrorMsg() and amiga.lib's
 *                       SetRexxVar() are here.
 *   Ports               the program's public ports are real
 *                       (shim_exec.c: CreatePort(), FindPort()).
 *   Macros              RxilLaunch() runs each macro in a thread of its
 *                       own (as ARexx ran each in a process of its own)
 *                       on Regina (shim_regina.c), or if it is a Lua
 *                       macro, on Lua (shim_lua.c). Its commands to
 *                       ADDRESS "AMPlot.1" arrive at the program's port
 *                       as ARexx messages, through Rxil's own
 *                       RxilCheckPort() (routines/Rexx/rxil_fix/), and the
 *                       reply sets RC and RESULT; values the program
 *                       returns with SetRexxVar() are set in the macro.
 *                       When the macro ends, its message is replied to
 *                       the program with the result, as ARexx replied
 *                       it.
 *   The clip list       SETCLIP()/GETCLIP() in macros, and the rxset
 *                       command (shim_system.c), share it.
 *   Rxil                the core of Rxil, the ARexx interface library
 *                       (only its shell and its "fix" files are in
 *                       routines/Rexx/; the rest was the 68000 rxil.lib):
 *                       invocations and their returns, command
 *                       dispatch through the program's command table.
 *
 * Macros are found as ARexx found them: the name as given, then with
 * the extension (".rexx"), then ".rex", ".rx" and ".lua", in the current
 * directory and then in REXX: (an assign: AMIGA_ASSIGN_REXX, else
 * ~/.config/amiga/REXX). Amiga paths are translated (shim_dospath.c). A
 * macro is a Lua macro if its name ends in ".lua" or its first line is
 * a "#!" line naming lua; any other is Rexx.
 *
 * Without either, rexxsyslib.library does not open, as on an Amiga
 * without ARexx: RxilInit() and so SetupREXX() fail, and the program
 * greys out its ARexx menu items itself (AMPlot: the Macros menu and
 * Fit/Macro fit). Anything that still tries to run a macro (an AMPlot
 * data file's REXXFIT command, say) reaches RxilLaunch(), which puts up
 * a requester saying ARexx is not available, and returns failure.
 */
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <pthread.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/socket.h>
#include <proto/exec.h>
#include <proto/intuition.h>
#include <exec/memory.h>

/* rxil.h declares RxilCleanup(struct RexxDef *) with a tag it never
 * defines (it means struct RxilDef). Declared here first, the tag has
 * file scope, so the definition below matches the prototype. */
struct RexxDef;
#define NO_PRAGMAS
#include "../../../routines/Rexx/rxil.h"
#include "shim_dos_internal.h"
#include "shim_rexx.h"
#include "shim_rexxsock.h"


/* Result of a refused launch: what ARexx itself returns for a fatal
 * error. Callers only test it for non-zero. */
#define SHIM_REXX_UNAVAILABLE RC_FATAL

int shim_rexx_available(void)
{
#ifdef SHIM_HAVE_AREXX
   return(1);
#else
   return(0);
#endif
}

/* ------------------------------------------------------------------ */
/* The requester (without Regina)                                      */
/* ------------------------------------------------------------------ */
static void not_available(const char *what, const char *name)
{
   struct IntuiText line[3], ok;
   char   namebuf[80];
   int    i, n = 2;

   snprintf(namebuf, sizeof(namebuf), "%s", name ? name : "");
   memset(line, 0, sizeof(line));
   memset(&ok, 0, sizeof(ok));
   line[0].IText = (STRPTR)"ARexx is not available on this system,";
   line[1].IText = (STRPTR)what;
   if(namebuf[0])
   {
      line[2].IText = (STRPTR)namebuf;
      n = 3;
   }
   for(i = 0; i < n; i++)
   {
      line[i].FrontPen = AUTOFRONTPEN;
      line[i].BackPen  = AUTOBACKPEN;
      line[i].DrawMode = AUTODRAWMODE;
      line[i].LeftEdge = AUTOLEFTEDGE;
      line[i].TopEdge  = (WORD)(AUTOTOPEDGE + 10 * i);
      line[i].NextText = (i + 1 < n) ? &line[i + 1] : NULL;
   }
   ok = line[0];
   ok.TopEdge  = AUTOTOPEDGE;
   ok.IText    = (STRPTR)"OK";
   ok.NextText = NULL;

   /* No window: the requester opens on the front screen. */
   AutoRequest(NULL, &line[0], NULL, &ok, 0, 0, 320, 80);
}

/* ------------------------------------------------------------------ */
/* rexxsyslib.library and amiga.lib                                    */
/* ------------------------------------------------------------------ */
/* A RexxMsg as this ARexx makes it: with a mark that IsRexxMsg()
 * knows, and the variables SetRexxVar() set, for the macro's thread to
 * apply when the reply arrives. */
struct ShimVar {
   struct ShimVar *next;
   char           *name, *value;
   long            length;
};

#define SHIM_RXMSG_MAGIC 0x41526578UL         /* "ARex" */

struct ShimRexxMsg {
   struct RexxMsg  rm;
   ULONG           magic;
   struct ShimVar *vars;
};

struct RexxMsg *CreateRexxMsg(struct MsgPort *port, char *ext, char *host)
{
   struct ShimRexxMsg *m = calloc(1, sizeof(*m));

   if(!m) return(NULL);
   m->rm.rm_Node.mn_Node.ln_Type = NT_MESSAGE;
   m->rm.rm_Node.mn_Node.ln_Name = (char *)RXSDIR;
   m->rm.rm_Node.mn_ReplyPort    = port;
   m->rm.rm_Node.mn_Length       = sizeof(struct RexxMsg);
   m->rm.rm_FileExt              = (STRPTR)ext;
   m->rm.rm_CommAddr             = (STRPTR)host;
   m->magic                      = SHIM_RXMSG_MAGIC;
   return(&m->rm);
}

static void free_vars(struct ShimRexxMsg *m)
{
   struct ShimVar *v, *next;
   for(v = m->vars; v; v = next)
   {
      next = v->next;
      free(v->name);
      free(v->value);
      free(v);
   }
   m->vars = NULL;
}

void DeleteRexxMsg(struct RexxMsg *msg)
{
   struct ShimRexxMsg *m = (struct ShimRexxMsg *)msg;
   if(!m) return;
   free_vars(m);
   m->magic = 0;
   free(m);
}

LONG IsRexxMsg(struct RexxMsg *msg)
{
   return(msg && ((struct ShimRexxMsg *)msg)->magic == SHIM_RXMSG_MAGIC);
}

/* An argstring is the string, after a RexxArg header; the pointer is
 * to the string (ra_Buff), as ARexx's was. */
#define ARG_HEADER offsetof(struct RexxArg, ra_Buff)

struct RexxArg *CreateArgstring(char *string, ULONG length)
{
   struct RexxArg *a = calloc(1, ARG_HEADER + length + 1);

   if(!a) return(NULL);
   a->ra_Size   = (LONG)(ARG_HEADER + length + 1);
   a->ra_Length = (UWORD)(length > 0xFFFF ? 0xFFFF : length);
   if(string && length) memcpy(a->ra_Buff, string, length);
   a->ra_Buff[length] = '\0';
   return((struct RexxArg *)a->ra_Buff);
}

void DeleteArgstring(struct RexxArg *arg)
{
   if(arg) free((char *)arg - ARG_HEADER);
}

static STRPTR argstring(const char *s)
{
   return((STRPTR)CreateArgstring((char *)s, (ULONG)strlen(s)));
}

/* ErrorMsg(): the text for an ARexx error code. Regina has already
 * written the full message on stderr; this is the short form for a
 * requester. Only called from the program's own task. */
LONG ErrorMsg(ULONG code, struct RexxArg **errmsg)
{
   static struct {
      struct RexxArg arg;
      char           more[64];
   } text;
   char buf[64];

   if(!errmsg) return(FALSE);
   if(code == SHIM_LUA_ERROR)
      snprintf(buf, sizeof(buf), "Lua error (see the terminal)");
   else
      snprintf(buf, sizeof(buf), "Rexx error %lu (see the terminal)",
               (unsigned long)code);
   memset(&text, 0, sizeof(text));
   strcpy((char *)text.arg.ra_Buff, buf);
   text.arg.ra_Length = (UWORD)strlen(buf);
   *errmsg = &text.arg;
   return(TRUE);
}

/* amiga.lib's SetRexxVar(): set a variable in the macro that sent the
 * message. The macro's thread is waiting for the reply; it sets the
 * variable when the reply arrives. 10: the message is not from ARexx. */
LONG SetRexxVar(struct Message *message, STRPTR varName, STRPTR value,
                LONG length)
{
   struct ShimRexxMsg *m = (struct ShimRexxMsg *)message;
   struct ShimVar     *v, **end;

   if(!IsRexxMsg((struct RexxMsg *)message) || !varName) return(10);
   if(length < 0) length = 0;
   if(!(v = calloc(1, sizeof(*v)))) return(3);         /* no memory */
   v->name   = strdup((char *)varName);
   v->value  = malloc((size_t)length + 1);
   if(!v->name || !v->value)
   {
      free(v->name); free(v->value); free(v);
      return(3);
   }
   if(length) memcpy(v->value, value, (size_t)length);
   v->value[length] = '\0';
   v->length = length;
   for(end = &m->vars; *end; end = &(*end)->next) ;
   *end = v;
   return(0);
}

/* ------------------------------------------------------------------ */
/* The clip list                                                       */
/* ------------------------------------------------------------------ */
struct Clip {
   struct Clip *next;
   char        *name, *value;
};
static struct Clip     *clips = NULL;
static pthread_mutex_t  clip_lock = PTHREAD_MUTEX_INITIALIZER;

char *shim_rexx_getclip(const char *name)
{
   struct Clip *c;
   char        *value = NULL;

   pthread_mutex_lock(&clip_lock);
   for(c = clips; c; c = c->next)
      if(!strcmp(c->name, name))
      {
         value = strdup(c->value);
         break;
      }
   pthread_mutex_unlock(&clip_lock);
   return(value);
}

void shim_rexx_setclip(const char *name, const char *value)
{
   struct Clip **p, *c;

   pthread_mutex_lock(&clip_lock);
   for(p = &clips; *p; p = &(*p)->next)
      if(!strcmp((*p)->name, name)) break;
   if(*p)                                    /* replace or remove        */
   {
      c = *p;
      if(value)
      {
         char *v = strdup(value);
         if(v) { free(c->value); c->value = v; }
      }
      else
      {
         *p = c->next;
         free(c->name); free(c->value); free(c);
      }
   }
   else if(value && (c = calloc(1, sizeof(*c))) != NULL)
   {
      c->name  = strdup(name);
      c->value = strdup(value);
      if(c->name && c->value) { c->next = clips; clips = c; }
      else { free(c->name); free(c->value); free(c); }
   }
   pthread_mutex_unlock(&clip_lock);
}

/* ------------------------------------------------------------------ */
/* Commands from a macro to a host                                     */
/* ------------------------------------------------------------------ */
/* Each macro thread's port for the replies to its commands */
static __thread struct MsgPort *reply_port = NULL;

/* The RexxMsg that launched the macro this thread runs: its commands
 * carry it in rm_TaskBlock (HostRexxLaunched()) */
static __thread struct RexxMsg *running_macro = NULL;

/* Send a command to port, as ARexx did, and wait for the reply */
static void send_command(struct MsgPort *port, const char *env,
                         const char *command, long *rc, char **result,
                         shim_setvar_fn *setvar, void *ctx)
{
   struct RexxMsg     *msg;
   struct ShimRexxMsg *m;
   struct ShimVar     *v;

   *rc     = 0;
   *result = NULL;
   if(!reply_port && !(reply_port = CreateMsgPort()))
   {
      *rc = RC_FATAL;
      return;
   }
   if(!(msg = CreateRexxMsg(reply_port, NULL, (char *)env)) ||
      !(msg->rm_Args[0] = argstring(command)))
   {
      if(msg) DeleteRexxMsg(msg);
      *rc = RC_FATAL;
      return;
   }
   msg->rm_Action    = RXCOMM | RXFF_RESULT;
   msg->rm_TaskBlock = (APTR)running_macro;

   PutMsg(port, (struct Message *)msg);
   WaitPort(reply_port);
   GetMsg(reply_port);

   *rc = msg->rm_Result1;
   if(msg->rm_Result1 == 0 && msg->rm_Result2)
   {
      *result = strdup((char *)msg->rm_Result2);
      DeleteArgstring((struct RexxArg *)msg->rm_Result2);
   }
   m = (struct ShimRexxMsg *)msg;
   for(v = m->vars; v; v = v->next)
      setvar(ctx, v->name, v->value, v->length);
   DeleteArgstring((struct RexxArg *)msg->rm_Args[0]);
   DeleteRexxMsg(msg);
}

/* A command to ADDRESS env, from a macro: to a port of this process or
 * of another */
int shim_rexx_command(const char *env, const char *command,
                      long *rc, char **result,
                      shim_setvar_fn *setvar, void *ctx)
{
   struct MsgPort *port;

   *rc     = 0;
   *result = NULL;
   if(!(port = shim_find_port_nocase(env))) return(SHIM_RXC_NOHOST);
   send_command(port, env, command, rc, result, setvar, ctx);
   return(SHIM_RXC_DONE);
}

/* ------------------------------------------------------------------ */
/* Ports between processes (shim_rexxsock.c)                           */
/* ------------------------------------------------------------------ */
/* The program's ARexx port (Rxil's public port; not its secret port,
 * whose commands are privileged, nor any other public port, such as a
 * console's reply port) is served on a socket of the same name: a
 * listening thread accepts connections, and a thread for each
 * connection passes its commands to the port as ARexx messages. */
struct Listener {
   struct Listener *next;
   struct MsgPort  *port;
   char            *name;
   int              fd;
   unsigned long    id;                 /* identifies the socket's name */
   volatile int     stop;
};
static struct Listener *listeners = NULL;
static pthread_mutex_t  listen_lock = PTHREAD_MUTEX_INITIALIZER;

struct Connection {
   int   fd;
   char *name;
};

static void send_var(void *ctx, const char *name, const char *value,
                     long length)
{
   rexxsock_send_var(*(int *)ctx, name, value, length);
}

static void *connection_thread(void *arg)
{
   struct Connection *c = arg;
   struct MsgPort    *port;
   char              *command, *result;
   long               rc;

   while(rexxsock_read_command(c->fd, &command) == 0)
   {
      result = NULL;
      if((port = shim_find_local_port(c->name)) != NULL)
         send_command(port, c->name, command, &rc, &result, send_var,
                      &c->fd);
      else
         rc = RC_FATAL;                      /* the port has gone */
      free(command);
      if(rexxsock_send_result(c->fd, rc, result) != 0)
      {
         free(result);
         break;
      }
      free(result);
   }
   close(c->fd);
   free(c->name);
   free(c);
   if(reply_port)
   {
      DeleteMsgPort(reply_port);
      reply_port = NULL;
   }
   return(NULL);
}

static int start_thread(void *(*fn)(void *), void *arg)
{
   pthread_t      thread;
   pthread_attr_t attr;
   int            r;

   pthread_attr_init(&attr);
   pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);
   r = pthread_create(&thread, &attr, fn, arg);
   pthread_attr_destroy(&attr);
   return(r);
}

static void *listen_thread(void *arg)
{
   struct Listener   *l = arg;
   struct Connection *c;
   int                fd;

   for(;;)
   {
      fd = accept4(l->fd, NULL, NULL, SOCK_CLOEXEC);
      if(l->stop)
      {
         if(fd >= 0) close(fd);
         break;
      }
      if(fd < 0)
      {
         if(errno == EINTR || errno == ECONNABORTED) continue;
         break;
      }
      if(!(c = calloc(1, sizeof(*c))) || !(c->name = strdup(l->name)))
      {
         free(c);
         close(fd);
         continue;
      }
      c->fd = fd;
      if(start_thread(connection_thread, c) != 0)
      {
         close(fd);
         free(c->name);
         free(c);
      }
   }
   free(l->name);
   free(l);
   return(NULL);
}

/* At exit (a program may end without RxilCleanup()), served names are
 * removed, so they are not left behind */
static void unserve_all(void)
{
   struct Listener *l;

   pthread_mutex_lock(&listen_lock);
   for(l = listeners; l; l = l->next) rexxsock_unlink(l->name, l->id);
   pthread_mutex_unlock(&listen_lock);
}

static void serve_port(struct MsgPort *port)
{
   static int       registered = 0;
   struct Listener *l;
   const char      *name = port->mp_Node.ln_Name;

   if(!name) return;
   if(!registered) registered = !atexit(unserve_all);
   pthread_mutex_lock(&listen_lock);
   for(l = listeners; l && l->port != port; l = l->next) ;
   pthread_mutex_unlock(&listen_lock);
   if(l) return;                                     /* already served */
   if(!(l = calloc(1, sizeof(*l))) || !(l->name = strdup(name)))
   {
      free(l);
      return;
   }
   l->port = port;
   if((l->fd = rexxsock_listen(name, &l->id)) < 0)
   {
      fprintf(stderr, "Rexx: port %s cannot be reached from other "
              "programs (see AMIGA_REXX_DIR)\n", name);
      free(l->name);
      free(l);
      return;
   }
   pthread_mutex_lock(&listen_lock);
   l->next   = listeners;
   listeners = l;
   pthread_mutex_unlock(&listen_lock);
   if(start_thread(listen_thread, l) != 0)
   {
      pthread_mutex_lock(&listen_lock);
      listeners = l->next;
      pthread_mutex_unlock(&listen_lock);
      rexxsock_unlisten(l->fd, l->name, l->id);
      free(l->name);
      free(l);
   }
}

void shim_rexx_port_removed(struct MsgPort *port)
{
   struct Listener **p, *l = NULL;

   pthread_mutex_lock(&listen_lock);
   for(p = &listeners; *p; p = &(*p)->next)
      if((*p)->port == port)
      {
         l  = *p;
         *p = l->next;
         break;
      }
   pthread_mutex_unlock(&listen_lock);
   if(l)
   {
      /* The listening thread frees l when its accept() fails */
      l->stop = 1;
      rexxsock_unlisten(l->fd, l->name, l->id);
   }
}

/* Proxies for other processes' ports: made once for each name, and
 * kept */
struct Proxy {
   struct MsgPort port;
   struct Proxy  *next;
   int            nocase;
};
static struct Proxy *proxies = NULL;

struct MsgPort *shim_rexx_remote_port(const char *name, int nocase)
{
#ifdef SHIM_HAVE_AREXX
   struct Proxy *p;
   int           fd;

   if((fd = rexxsock_connect(name, nocase)) < 0) return(NULL);
   close(fd);
   pthread_mutex_lock(&listen_lock);
   for(p = proxies; p; p = p->next)
      if(p->nocase == nocase && !strcmp(p->port.mp_Node.ln_Name, name))
         break;
   if(!p && (p = calloc(1, sizeof(*p))) != NULL)
   {
      if(!(p->port.mp_Node.ln_Name = strdup(name)))
      {
         free(p);
         p = NULL;
      }
      else
      {
         p->port.mp_Node.ln_Type = SHIM_NT_REMOTEPORT;
         p->port.mp_Flags        = PA_IGNORE;
         NewList(&p->port.mp_MsgList);
         p->nocase = nocase;
         p->next   = proxies;
         proxies   = p;
      }
   }
   pthread_mutex_unlock(&listen_lock);
   return(p ? &p->port : NULL);
#else
   (void)name; (void)nocase;
   return(NULL);
#endif
}

/* A variable from the other process, set on the message as the host
 * would have set it */
static void queue_var(void *ctx, const char *name, const char *value,
                      long length)
{
   SetRexxVar((struct Message *)ctx, (STRPTR)name, (STRPTR)value, length);
}

struct Forward {
   struct RexxMsg *msg;
   struct Proxy   *proxy;
};

static void *forward_thread(void *arg)
{
   struct Forward *f     = arg;
   struct RexxMsg *msg   = f->msg;
   struct Proxy   *proxy = f->proxy;
   char           *result = NULL;
   long            rc = RC_FATAL;
   int             fd;

   if((fd = rexxsock_connect(proxy->port.mp_Node.ln_Name,
                             proxy->nocase)) >= 0)
   {
      if(rexxsock_command(fd, (char *)msg->rm_Args[0], &rc, &result,
                          queue_var, msg) != 0)
         rc = RC_FATAL;
      close(fd);
   }
   free(f);
   msg->rm_Result1 = rc;
   msg->rm_Result2 = (rc == 0 && result && (msg->rm_Action & RXFF_RESULT))
                     ? (intptr_t)argstring(result) : 0;
   free(result);
   ReplyMsg((struct Message *)msg);
   return(NULL);
}

void shim_rexx_remote_putmsg(struct MsgPort *port, struct Message *message)
{
   struct RexxMsg *msg = (struct RexxMsg *)message;
   struct Forward *f;

   if(IsRexxMsg(msg) && (msg->rm_Action & RXCODEMASK) == RXCOMM &&
      msg->rm_Args[0] && (f = malloc(sizeof(*f))) != NULL)
   {
      f->msg   = msg;
      f->proxy = (struct Proxy *)port;
      if(start_thread(forward_thread, f) == 0) return;
      free(f);
   }
   if(IsRexxMsg(msg))
   {
      msg->rm_Result1 = RC_FATAL;
      msg->rm_Result2 = 0;
   }
   ReplyMsg(message);
}

/* ------------------------------------------------------------------ */
/* Running a macro                                                     */
/* ------------------------------------------------------------------ */
/* Is there a regular file at this host path? */
static int is_file(const char *path)
{
   struct stat st;
   return(stat(path, &st) == 0 && S_ISREG(st.st_mode));
}

/* Find the macro called name (an Amiga name, possibly a path), as ARexx
 * did: as given, then with the extension; where no directory is given,
 * in the current directory and then in REXX:. */
static int find_macro(const char *name, const char *ext, char *host,
                      size_t hostsize)
{
   static const char *const other[] = { "rexx", "rex", "rx", "lua", NULL };
   char        try_name[6][512], amiga[600];
   int         j;
   const char *last = strrchr(name, '/');
   int         ntry = 0, i, has_dir;

   if(!last) last = strrchr(name, ':');
   last = last ? last + 1 : name;
   has_dir = (last != name);

   snprintf(try_name[ntry++], sizeof(try_name[0]), "%s", name);
   if(!strchr(last, '.'))
   {
      /* The program's extension, then the other Rexx ones, then Lua's */
      if(ext && *ext)
         snprintf(try_name[ntry++], sizeof(try_name[0]), "%s.%s", name,
                  ext);
      for(j = 0; other[j]; j++)
         if(!ext || strcasecmp(ext, other[j]))
            snprintf(try_name[ntry++], sizeof(try_name[0]), "%s.%s", name,
                     other[j]);
   }

   for(i = 0; i < ntry; i++)
   {
      if(shim_dos_hostpath(try_name[i], host, hostsize, 0) == 0 &&
         is_file(host))
         return(1);
      if(!has_dir)
      {
         snprintf(amiga, sizeof(amiga), "REXX:%s", try_name[i]);
         if(shim_dos_hostpath(amiga, host, hostsize, 0) == 0 &&
            is_file(host))
            return(1);
      }
   }
   return(0);
}

/* Is the macro at this host path in Lua? Its name ends in ".lua", or
 * its first line is a "#!" line naming lua. */
static int is_lua(const char *path)
{
   const char *dot = strrchr(path, '.');
   char        line[256];
   FILE       *fp;
   int         lua = 0;

   if(dot && !strcasecmp(dot, ".lua")) return(1);
   if((fp = fopen(path, "r")) != NULL)
   {
      if(fgets(line, sizeof(line), fp) && line[0] == '#' && line[1] == '!')
         lua = (strstr(line, "lua") != NULL);
      fclose(fp);
   }
   return(lua);
}

/* The thread that runs one macro: the RexxMsg it was launched with is
 * replied when it ends, with its results, as ARexx replied it. */
static void *macro_thread(void *arg)
{
   struct RexxMsg *msg = arg;
   const char     *argv[MAXRMARG];
   char           *line = NULL, *name, *rest = NULL, *result = NULL,
                   path[1024];
   int             argc = 0, function, i, err;
   long            rc = 0;

   running_macro = msg;
   function = (msg->rm_Action & RXCODEMASK) == RXFUNC;
   if(function)
   {
      /* The function's name, then its arguments */
      name = (char *)msg->rm_Args[0];
      for(i = 1; i <= (int)(msg->rm_Action & RXARGMASK) && i < MAXRMARG;
          i++)
         argv[argc++] = msg->rm_Args[i] ? (char *)msg->rm_Args[i] : "";
   }
   else
   {
      /* A command line: the macro's name (quoted if it has spaces), then
         its argument string */
      line = strdup((char *)msg->rm_Args[0]);
      name = line ? line : (char *)msg->rm_Args[0];
      if(line)
      {
         while(*name == ' ' || *name == '\t') name++;
         if(*name == '"' || *name == '\'')
         {
            char q = *name++;
            rest = strchr(name, q);
         }
         else
            rest = name + strcspn(name, " \t");
         if(rest && *rest)
         {
            *rest++ = '\0';
            while(*rest == ' ' || *rest == '\t') rest++;
         }
         if(rest && *rest) argv[argc++] = rest;
      }
   }

   if(!find_macro(name, (char *)msg->rm_FileExt, path, sizeof(path)))
   {
      /* ARexx: RC 5, error 1, "Program not found" */
      fprintf(stderr, "Rexx: program not found: %s\n", name);
      msg->rm_Result1 = RC_WARN;
      msg->rm_Result2 = ERR10_001;
   }
   else if((err = (is_lua(path) ? shim_lua_run : shim_regina_run)
                  (path, NULL, argc, argv, function,
                   (char *)msg->rm_CommAddr, &rc, &result)) != 0)
   {
      msg->rm_Result1 = RC_ERROR;
      msg->rm_Result2 = err;
   }
   else if((msg->rm_Action & RXFF_RESULT) && result)
   {
      /* The result string was asked for: returned with RC 0 */
      msg->rm_Result1 = 0;
      msg->rm_Result2 = (intptr_t)argstring(result);
   }
   else
   {
      msg->rm_Result1 = rc;
      msg->rm_Result2 = 0;
   }
   free(result);
   free(line);
   if(reply_port)
   {
      DeleteMsgPort(reply_port);
      reply_port = NULL;
   }
   ReplyMsg((struct Message *)msg);
   return(NULL);
}

/* Start the macro for msg in a thread of its own; 0 if it started */
static int start_macro(struct RexxMsg *msg)
{
   return(start_thread(macro_thread, msg));
}

/* ------------------------------------------------------------------ */
/* Rxil core                                                           */
/* ------------------------------------------------------------------ */
/* Marks an orphan invocation (RxilLaunch()) */
static const char orphan_mark[] = "orphan";

/* The message of the macro last launched (HostRexxLaunched()) */
static APTR last_launched = NULL;

APTR HostRexxLaunched(void)
{
   return(last_launched);
}

/* Whether the macro launched with message macro is still out: its
 * invocation (which may since have been handed to an orphan) is on the
 * list and has not returned */
BOOL HostRexxRunning(APTR macro)
{
   struct RxilInvocation *rxi;

   if(!macro || !global_rdef) return(FALSE);
   for(rxi = global_rdef->Invocations; rxi; rxi = rxi->Next)
      if(rxi->RexxMsg == (struct RexxMsg *)macro)
         return(rxi->State == RXIL_STATE_PENDING);
   return(FALSE);
}

struct RxilInvocation *RxilCreateRxi(char *name, ULONG type)
{
   struct RxilInvocation *rxi;

   rxi = AllocMem(sizeof(struct RxilInvocation), MEMF_PUBLIC | MEMF_CLEAR);
   if(rxi == NULL) return(NULL);
   rxi->State = RXIL_STATE_AVAILABLE;
   rxi->Type  = type;
   rxi->Name  = name;
   if(global_rdef)
   {
      /* The first call comes just after RxilInit(): from now on, other
         processes can reach the program's port */
      if(global_rdef->PublicPort) serve_port(global_rdef->PublicPort);
      rxi->IHostPort = global_rdef->HostPort;
      rxi->FileExt   = global_rdef->Extension;
      rxi->Console   = global_rdef->Console;
      rxi->CommAddr  = global_rdef->PortName;
   }
   return(rxi);
}

/* Take rxi off the list of invocations, if it is on it */
static void unlink_rxi(struct RxilInvocation *rxi)
{
   struct RxilInvocation **p;

   if(!global_rdef) return;
   for(p = &global_rdef->Invocations; *p; p = &(*p)->Next)
      if(*p == rxi)
      {
         *p = rxi->Next;
         rxi->Next = NULL;
         return;
      }
}

void RxilDeleteRxi(struct RxilInvocation *rxi)
{
   if(!rxi) return;
   unlink_rxi(rxi);
   FreeMem(rxi, sizeof(struct RxilInvocation));
}

/* Free an invocation's message, once it has been replied */
static void free_invocation_msg(struct RexxMsg *msg)
{
   int i;

   if(!msg) return;
   for(i = 0; i < MAXRMARG + 1; i++)
      if(msg->rm_Args[i]) DeleteArgstring((struct RexxArg *)msg->rm_Args[i]);
   if(msg->rm_Result1 == 0 && msg->rm_Result2)
      DeleteArgstring((struct RexxArg *)msg->rm_Result2);
   DeleteRexxMsg(msg);
}

void RxilCleanupReturn(struct RxilInvocation *rxi)
{
   if(!rxi) return;
   free_invocation_msg(rxi->RexxMsg);
   rxi->RexxMsg = NULL;
   rxi->State   = RXIL_STATE_AVAILABLE;
}

/* Launch the macro (RXCOMM) or function (RXFUNC) rxi names. Returns 0
 * if it was launched: its return arrives at the program's port later
 * (RxilCheckPort(), RxilGetReturn()). */
LONG RxilLaunch(struct RxilInvocation *rxi)
{
#ifdef SHIM_HAVE_AREXX
   struct RexxMsg *msg;
   struct MsgPort *reply;
   int             i, n = 0;

   if(!rxi || !rxi->Name || !global_rdef) return(RXERR_FAILED);

   /* Still out from an earlier launch (Rxil's shell reuses one for each
      macro): that macro is handed to an orphan, so this one can go now.
      (Waiting for it could wait for ever: it may be the macro whose
      command led here.) */
   if(rxi->State == RXIL_STATE_PENDING)
   {
      struct RxilInvocation *orphan = RxilCreateRxi(NULL, rxi->Type);
      if(!orphan) return(RXERR_NO_MEMORY);
      orphan->IHostPort = (char *)orphan_mark;
      orphan->RexxMsg   = rxi->RexxMsg;
      orphan->State     = RXIL_STATE_PENDING;
      orphan->Next      = global_rdef->Invocations;
      global_rdef->Invocations = orphan;
      rxi->RexxMsg = NULL;
      rxi->State   = RXIL_STATE_AVAILABLE;
   }
   if(rxi->State == RXIL_STATE_RETURNED) RxilCleanupReturn(rxi);

   reply = global_rdef->SecretPort ? global_rdef->SecretPort
                                   : global_rdef->PublicPort;
   if(!(msg = CreateRexxMsg(reply, rxi->FileExt, rxi->CommAddr)))
      return(RXERR_NO_MEMORY);
   msg->rm_Args[0] = argstring(rxi->Name);
   if(rxi->Type == RXFUNC)
   {
      for(i = 1; i < MAXRMARG && rxi->FuncArg[i]; i++, n++)
         msg->rm_Args[i] = argstring(rxi->FuncArg[i]);
      msg->rm_Action = RXFUNC | RXFF_RESULT | n;
   }
   else
      msg->rm_Action = RXCOMM | (LONG)rxi->ActionFlags;

   rxi->RexxMsg = msg;
   rxi->State   = RXIL_STATE_PENDING;
   unlink_rxi(rxi);
   rxi->Next = global_rdef->Invocations;
   global_rdef->Invocations = rxi;

   if(start_macro(msg) != 0)
   {
      unlink_rxi(rxi);
      rxi->RexxMsg = NULL;
      rxi->State   = RXIL_STATE_AVAILABLE;
      free_invocation_msg(msg);
      return(RXERR_FAILED);
   }
   last_launched = msg;
   return(0);
#else
   if(rxi && rxi->Type == RXFUNC)
      not_available("so this ARexx function cannot be run:",
                    rxi->Name);
   else
      not_available("so this ARexx macro cannot be run:",
                    rxi ? rxi->Name : NULL);
   return(SHIM_REXX_UNAVAILABLE);
#endif
}

/* An invocation that has returned and not yet been handled. Orphans
 * (RxilLaunch()) are freed here, unseen. */
struct RxilInvocation *RxilGetReturn(void)
{
   struct RxilInvocation *rxi, *next;

   if(!global_rdef) return(NULL);
   for(rxi = global_rdef->Invocations; rxi; rxi = next)
   {
      next = rxi->Next;
      if(rxi->State != RXIL_STATE_RETURNED) continue;
      if(rxi->IHostPort != (char *)orphan_mark) return(rxi);
      RxilCleanupReturn(rxi);
      RxilDeleteRxi(rxi);
   }
   return(NULL);
}

BOOL RxilPending(void)
{
   struct RxilInvocation *rxi;

   if(!global_rdef) return(FALSE);
   for(rxi = global_rdef->Invocations; rxi; rxi = rxi->Next)
      if(rxi->State == RXIL_STATE_PENDING) return(TRUE);
   return(FALSE);
}

/* No cancel requester (SetupREXX() sets RXIL_NO_ABORT) */
BOOL RxilCheckCancel(void)                 { return(FALSE); }
void RxilCancel(void)                      { }
void RxilEndCancel(void)                   { }

/* After a command: a result string stands only if it was asked for and
 * the command succeeded (otherwise rm_Result2 is an error code). */
void RxilCheckResult(struct RexxMsg *rexxmsg)
{
   if(!rexxmsg) return;
   if(rexxmsg->rm_Result1 == 0 && rexxmsg->rm_Result2 &&
      !(rexxmsg->rm_Action & RXFF_RESULT))
   {
      DeleteArgstring((struct RexxArg *)rexxmsg->rm_Result2);
      rexxmsg->rm_Result2 = 0;
   }
}

/* Run a command from a macro: look it up in the program's command
 * table (by name, ignoring case unless the entry says otherwise), check
 * where it came from and its number of arguments, and call it. The
 * arguments are in RXIL_ARGV()/RXIL_ARGC (the command is the first). */
void RxilDispatch(struct RexxMsg *rexxmsg, char *cmd)
{
   struct RxilFunction *f;
   int                  nargs;

   if(!rexxmsg || !cmd || !global_rdef || !global_rdef->CommandTable)
      return;
   nargs = (int)global_rdef->ArgCount - 1;
   for(f = global_rdef->CommandTable; f->Name; f++)
   {
      if(f->CaseFlag ? strcmp(f->Name, cmd) : strcasecmp(f->Name, cmd))
         continue;
      if(f->Privilege == RXIL_SECRET &&
         global_rdef->FromRexx != RXIL_SECRET)
         rexxmsg->rm_Result1 = RXERR_NOT_A_HARMLESS_CMD;
      else if(nargs < (int)f->MinArgs)
         rexxmsg->rm_Result1 = RXERR_NO_ARGUMENT;
      else if(nargs > (int)f->MaxArgs)
         rexxmsg->rm_Result1 = RXERR_TOO_MANY_ARGS;
      else if(f->Func)
         f->Func(rexxmsg);
      return;
   }
   rexxmsg->rm_Result1 = RXERR_UNKNOWN_CMD;
}

/* Rxil makes its ports with CreatePort(), which makes them public. A
 * port is kept (only made private) while a macro could still reply to
 * it, as one might if the program quits with macros running. */
void RxilDeletePort(struct MsgPort *port)
{
   struct Message *msg;

   if(port == NULL) return;
   if(RxilPending())
   {
      if(port->mp_Node.ln_Succ) RemPort(port);
      return;
   }
   while((msg = GetMsg(port)) != NULL) ReplyMsg(msg);
   DeletePort(port);
}

/* Undo RxilInit() (routines/Rexx/rxil_fix/init.c). */
void RxilCleanup(struct RexxDef *def)
{
   struct RxilDef *rdef = (struct RxilDef *)def;

   if(rdef == NULL) return;
   if(rdef->PublicPort) RxilDeletePort(rdef->PublicPort);
   if(rdef->SecretPort) RxilDeletePort(rdef->SecretPort);
   if(RexxSysBase)
   {
      CloseLibrary((struct Library *)RexxSysBase);
      RexxSysBase = NULL;
   }
   FreeMem(rdef, sizeof(struct RxilDef));
}

/* ------------------------------------------------------------------ */
/* The SAS/C library                                                   */
/* ------------------------------------------------------------------ */
/* Unsigned to decimal string; returns the number of characters. The
 * caller's buffer must hold them: 10 for an int, 20 for a 64-bit long
 * (Rxil passes FindTask(NULL) here, into a 24-byte buffer). */
int stcu_d(char *out, unsigned int value)
{
   return(sprintf(out, "%u", value));
}

int stcul_d(char *out, unsigned long value)
{
   return(sprintf(out, "%lu", value));
}
