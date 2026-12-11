/* ARexx on Regina REXX: the interface between shim_rexx.c (the Amiga
 * side: rexxsyslib.library, the Rxil core, ports and messages) and
 * shim_regina.c (the only file that includes Regina's <rexxsaa.h>,
 * whose ULONG, LONG, SHORT... are not the Amiga's). Only C types cross
 * it. */
#ifndef SHIM_REXX_H
#define SHIM_REXX_H

/* ---- shim_regina.c ---------------------------------------------- */

/* Run a Rexx program file in this thread, as ARexx ran a macro:
 *   path        the host path of the program (with source, its name)
 *   source      NULL, or the program itself (rx 'say 1')
 *   argc, argv  its arguments: one string for a command (the rest of
 *               the command line), up to 15 for a function
 *   function    called as a function (RXFUNC) rather than a command
 *   env         the initial ADDRESS (the host that launched it, e.g.
 *               "AMPlot.1")
 * Returns 0 if it ran: *rc is its numeric result (0 if none, or not a
 * whole number) and *result its result string, malloc()ed (NULL if
 * none). Otherwise the Rexx error number (e.g. a syntax error), which
 * Regina has reported on stderr. */
int  shim_regina_run(const char *path, const char *source,
                     int argc, const char *const *argv,
                     int function, const char *env,
                     long *rc, char **result);

/* ---- shim_lua.c -------------------------------------------------- */

/* Run a Lua macro in this thread, as shim_regina_run() runs a Rexx one
 * (the same arguments and results). Returns 0 if it ran, else
 * SHIM_LUA_ERROR (Lua has reported the error on stderr). */
int  shim_lua_run(const char *path, const char *source,
                  int argc, const char *const *argv,
                  int function, const char *env,
                  long *rc, char **result);

/* The error code of a Lua macro that failed: above the Rexx error
 * numbers (1-100) */
#define SHIM_LUA_ERROR 1000

/* ---- shim_rexx.c (or rx.c), called from shim_regina.c and
 *      shim_lua.c --------------------------------------------------- */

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

/* ---- ports between processes (shim_exec.c) ---------------------- */
struct MsgPort;
struct Message;

/* ln_Type of a proxy for another process's port */
#define SHIM_NT_REMOTEPORT 0xF0

/* A public port is being removed: if it was served to other processes
 * (the program's ARexx port), stop */
void  shim_rexx_port_removed(struct MsgPort *port);
/* A proxy for another process's port of that name (nocase: ignoring
 * case), or NULL if there is none */
struct MsgPort *shim_rexx_remote_port(const char *name, int nocase);
/* PutMsg() to a proxy: an ARexx command is sent to the other process
 * and the message replied with its results; anything else is replied
 * at once, having failed */
void  shim_rexx_remote_putmsg(struct MsgPort *port, struct Message *msg);

/* shim_exec.c: this process's public port of that exact name */
struct MsgPort *shim_find_local_port(const char *name);
/* shim_exec.c: FindPort(), then ignoring case */
struct MsgPort *shim_find_port_nocase(const char *name);

/* ---- for shim_system.c ------------------------------------------ */

/* Is ARexx (macros on Regina, Lua or both) built in? */
int   shim_rexx_available(void);

#endif /* SHIM_REXX_H */
