/* ARexx on Regina REXX: the interface between shim_rexx.c (the Amiga
 * side: rexxsyslib.library, the Rxil core, ports and messages) and
 * shim_regina.c (the only file that includes Regina's <rexxsaa.h>,
 * whose ULONG, LONG, SHORT... are not the Amiga's). Only C types cross
 * it. */
#ifndef SHIM_REXX_H
#define SHIM_REXX_H

/* ---- shim_regina.c ---------------------------------------------- */

/* Run a Rexx program file in this thread, as ARexx ran a macro:
 *   path        the host path of the program
 *   argc, argv  its arguments: one string for a command (the rest of
 *               the command line), up to 15 for a function
 *   function    called as a function (RXFUNC) rather than a command
 *   env         the initial ADDRESS (the host that launched it, e.g.
 *               "AMPlot.1")
 * Returns 0 if it ran: *rc is its numeric result (0 if none, or not a
 * whole number) and *result its result string, malloc()ed (NULL if
 * none). Otherwise the Rexx error number (e.g. a syntax error), which
 * Regina has reported on stderr. */
int  shim_regina_run(const char *path, int argc, const char *const *argv,
                     int function, const char *env,
                     long *rc, char **result);

/* ---- shim_rexx.c, called from shim_regina.c --------------------- */

/* Results of shim_rexx_command() */
#define SHIM_RXC_DONE     0      /* sent to the host and replied         */
#define SHIM_RXC_NOHOST   1      /* no public port of that name          */

/* Callback through which the host's SetRexxVar() calls reach the
 * macro's variables (applied in the macro's own thread). */
typedef void shim_setvar_fn(void *ctx, const char *name,
                            const char *value, long length);

/* Send a command to the public port named env, as ARexx did for a
 * command to ADDRESS env, and wait for the reply: *rc is its return
 * code, *result its result string (malloc()ed, or NULL); variables the
 * host set with SetRexxVar() are passed to setvar. */
int  shim_rexx_command(const char *env, const char *command,
                       long *rc, char **result,
                       shim_setvar_fn *setvar, void *ctx);

/* The clip list (ARexx's SETCLIP()/GETCLIP(), the rxset command):
 * getclip returns a malloc()ed copy of the value, or NULL if there is
 * none; setclip with value NULL removes the entry. */
char *shim_rexx_getclip(const char *name);
void  shim_rexx_setclip(const char *name, const char *value);

/* ---- for shim_system.c ------------------------------------------ */

/* Is ARexx (Regina) built in? */
int   shim_rexx_available(void);

#endif /* SHIM_REXX_H */
