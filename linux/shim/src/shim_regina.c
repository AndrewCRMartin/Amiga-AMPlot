/* ARexx macros on Regina REXX (libregina): the one file that includes
 * <rexxsaa.h>. See shim_rexx.h for the interface, and shim_rexx.c for
 * the Amiga side.
 *
 * A macro runs in its own thread (as each ran in its own process under
 * ARexx), with RexxStart(). A command to any ADDRESS goes first to the
 * command exit here: if a public port of that name exists (the host,
 * "AMPlot.1"), the command is sent there as an ARexx message and RC
 * and RESULT are set from the reply, as ARexx did; otherwise COMMAND,
 * SYSTEM, PATH and CMD are left to Regina (the shell), and any other
 * name is "host environment not found". The clip list functions
 * SETCLIP() and GETCLIP() are ARexx's; Regina's other ARexx built-in
 * functions are switched on (REGINA_OPTIONS=AREXX_BIFS, unless the user
 * has set REGINA_OPTIONS). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <ctype.h>
#include "shim_rexx.h"

#ifdef SHIM_HAVE_REGINA

#define INCL_RXSYSEXIT
#define INCL_RXSHV
#define INCL_RXFUNC
#include <rexxsaa.h>

#define EXIT_NAME "SHIM_AREXX"

/* A Regina string as a C string, malloc()ed */
static char *cstring(const char *s, size_t len)
{
   char *c = malloc(len + 1);
   if(c)
   {
      if(len) memcpy(c, s, len);
      c[len] = '\0';
   }
   return(c);
}

/* Give a Regina result string the value s: in the buffer it came with
 * if that is long enough (RXAUTOBUFLEN), else in one from Regina */
static void set_rxstring(RXSTRING *r, const char *s)
{
   size_t len = strlen(s);
   if(!r->strptr || r->strlength < len + 1)
   {
      char *p = RexxAllocateMemory(len + 1);
      if(!p) { r->strlength = 0; return; }
      r->strptr = p;
   }
   memcpy(r->strptr, s, len + 1);
   r->strlength = len;
}

/* Set (value non-NULL) or drop a variable of the running macro. The
 * name is taken as it is (a compound name's tail is not substituted),
 * as SetRexxVar() did; symbols are case-blind, so it is upper-cased. */
static void pool_set(const char *name, const char *value, long length)
{
   SHVBLOCK b;
   char    *up = strdup(name);
   char    *p;

   if(!up) return;
   for(p = up; *p; p++) *p = (char)toupper((unsigned char)*p);
   memset(&b, 0, sizeof(b));
   b.shvcode = value ? RXSHV_SET : RXSHV_DROPV;
   MAKERXSTRING(b.shvname, up, strlen(up));
   b.shvnamelen = strlen(up);
   if(value)
   {
      MAKERXSTRING(b.shvvalue, (char *)value, (ULONG)length);
      b.shvvaluelen = (ULONG)length;
   }
   RexxVariablePool(&b);
   free(up);
}

static void setvar(void *ctx, const char *name, const char *value,
                   long length)
{
   (void)ctx;
   pool_set(name, value, length);
}

/* Environments Regina runs itself (as the shell) */
static int regina_env(const char *env)
{
   static const char *const own[] = { "COMMAND", "SYSTEM", "PATH", "CMD",
                                      "REGINA", NULL };
   int i;
   for(i = 0; own[i]; i++)
      if(!strcasecmp(env, own[i])) return(1);
   return(0);
}

/* The command exit: every command the macro issues comes here first. */
static LONG APIENTRY command_exit(LONG function, LONG subfunction,
                                  PEXIT parm)
{
   RXCMDHST_PARM *c = (RXCMDHST_PARM *)parm;
   char *env, *cmd, *result = NULL, buf[32];
   long  rc = 0;
   int   r;

   if(function != RXCMD || subfunction != RXCMDHST) return(RXEXIT_NOT_HANDLED);
   env = cstring((const char *)c->rxcmd_address, c->rxcmd_addressl);
   cmd = cstring(c->rxcmd_command.strptr, c->rxcmd_command.strlength);
   if(!env || !cmd)
   {
      free(env); free(cmd);
      return(RXEXIT_NOT_HANDLED);
   }

   r = shim_rexx_command(env, cmd, &rc, &result, setvar, NULL);
   if(r == SHIM_RXC_NOHOST)
   {
      if(regina_env(env))
      {
         free(env); free(cmd);
         return(RXEXIT_NOT_HANDLED);
      }
      /* ARexx: error 13, "Host environment not found" */
      fprintf(stderr, "Rexx: host environment not found: %s\n", env);
      c->rxcmd_flags.rxfcfail = 1;
      set_rxstring(&c->rxcmd_retc, "-13");
      free(env); free(cmd);
      return(RXEXIT_HANDLED);
   }

   /* RESULT: the result string if there was one (with RC 0), else
      dropped, as ARexx left it after a command */
   if(rc == 0 && result) pool_set("RESULT", result, (long)strlen(result));
   else                  pool_set("RESULT", NULL, 0);
   free(result);

   /* A non-zero return code raises ERROR (and sets RC), as in ARexx */
   if(rc != 0) c->rxcmd_flags.rxfcerr = 1;
   snprintf(buf, sizeof(buf), "%ld", rc);
   set_rxstring(&c->rxcmd_retc, buf);
   free(env); free(cmd);
   return(RXEXIT_HANDLED);
}

/* GETCLIP(name): the value in the clip list, or "" */
static APIRET APIENTRY fn_getclip(PCSZ name, ULONG argc, PRXSTRING argv,
                                  PCSZ queue, PRXSTRING ret)
{
   char *key, *value;
   (void)name; (void)queue;

   if(argc != 1 || !argv[0].strptr) return(40);     /* invalid call */
   key   = cstring(argv[0].strptr, argv[0].strlength);
   value = key ? shim_rexx_getclip(key) : NULL;
   set_rxstring(ret, value ? value : "");
   free(key);
   free(value);
   return(0);
}

/* SETCLIP(name[, value]): set the entry, or remove it if there is no
 * value; returns 1 */
static APIRET APIENTRY fn_setclip(PCSZ name, ULONG argc, PRXSTRING argv,
                                  PCSZ queue, PRXSTRING ret)
{
   char *key, *value = NULL;
   (void)name; (void)queue;

   if(argc < 1 || argc > 2 || !argv[0].strptr) return(40);
   key = cstring(argv[0].strptr, argv[0].strlength);
   if(argc == 2 && argv[1].strptr && argv[1].strlength)
      value = cstring(argv[1].strptr, argv[1].strlength);
   if(key) shim_rexx_setclip(key, value);
   free(key);
   free(value);
   set_rxstring(ret, "1");
   return(0);
}

int shim_regina_run(const char *path, const char *source,
                    int argc, const char *const *argv,
                    int function, const char *env,
                    long *rc, char **result)
{
   RXSYSEXIT exits[2];
   RXSTRING  args[16], res, instore[2];
   SHORT     retcode = 0;
   APIRET    r;
   int       i;

   *rc     = 0;
   *result = NULL;
   if(argc > 16) argc = 16;

   /* ARexx's built-in functions (READLN(), WRITELN(), ...) */
   setenv("REGINA_OPTIONS", "AREXX_BIFS", 0);

   /* Registered for this thread (a second registration is refused, and
      harmless) */
   RexxRegisterExitExe(EXIT_NAME, (RexxExitHandler *)command_exit, NULL);
   RexxRegisterFunctionExe("GETCLIP", (RexxFunctionHandler *)fn_getclip);
   RexxRegisterFunctionExe("SETCLIP", (RexxFunctionHandler *)fn_setclip);

   exits[0].sysexit_name = EXIT_NAME;
   exits[0].sysexit_code = RXCMD;
   exits[1].sysexit_name = NULL;
   exits[1].sysexit_code = RXENDLST;

   for(i = 0; i < argc; i++)
      MAKERXSTRING(args[i], (char *)argv[i], strlen(argv[i]));
   MAKERXSTRING(res, NULL, 0);
   if(source)                    /* the program itself, not a file */
   {
      MAKERXSTRING(instore[0], (char *)source, strlen(source));
      MAKERXSTRING(instore[1], NULL, 0);
   }

   r = RexxStart(argc, args, path, source ? instore : NULL, env,
                 function ? RXFUNCTION : RXCOMMAND, exits, &retcode, &res);
   if((LONG)r < 0)                       /* a Rexx error, already shown */
   {
      if(res.strptr) RexxFreeMemory(res.strptr);
      return((int)-(LONG)r);
   }
   *rc = retcode;
   if(res.strptr)
   {
      *result = cstring(res.strptr, res.strlength);
      RexxFreeMemory(res.strptr);
   }
   return(0);
}

#else /* !SHIM_HAVE_REGINA */

/* A Rexx macro, with only Lua macros built in (shim_lua.c) */
int shim_regina_run(const char *path, const char *source,
                    int argc, const char *const *argv,
                    int function, const char *env,
                    long *rc, char **result)
{
   (void)source; (void)argc; (void)argv; (void)function; (void)env;
   fprintf(stderr, "Rexx macros are not available (built without "
           "Regina REXX; Lua macros are): %s\n", path);
   *rc     = 0;
   *result = NULL;
   return(48);                           /* "Failure in system service" */
}

#endif /* SHIM_HAVE_REGINA */
