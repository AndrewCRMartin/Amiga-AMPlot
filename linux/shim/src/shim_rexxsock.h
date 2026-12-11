/* ARexx ports between processes: a program's public ports are Unix
 * sockets of the same names, in a directory only the user can use, so
 * that the rx command (linux/rx/rx.c), and macros run by another
 * program on the shim, can send commands to them as ARexx did.
 *
 * Shared by the shim (shim_rexx.c) and rx, so plain C and POSIX only.
 *
 * The directory is $AMIGA_REXX_DIR if set, else
 * $XDG_RUNTIME_DIR/amiga-rexx, else /tmp/amiga-rexx-<uid>.
 *
 * The protocol, on one connection, any number of times:
 *   client:  "C <n>\n" and the command, n bytes
 *   server:  for each variable the host set (SetRexxVar()):
 *            "V <n> <m>\n", the name (n bytes) and the value (m bytes);
 *            then "R <rc> <n>\n" and the result string (n bytes), or
 *            "R <rc> -1\n" when there is none.
 */
#ifndef SHIM_REXXSOCK_H
#define SHIM_REXXSOCK_H

typedef void rexxsock_setvar_fn(void *ctx, const char *name,
                                const char *value, long length);

/* Connect to the port called name: the exact name, else (nocase) one
 * whose name differs only in case. Returns the socket, or -1 if there
 * is no such port (a socket left by a program that has gone is
 * removed). */
int  rexxsock_connect(const char *name, int nocase);

/* Is there a live port of that name (exactly)? */
int  rexxsock_exists(const char *name);

/* Send a command and read the reply: 0, or -1 if the connection
 * failed. *result is malloc()ed, or NULL. */
int  rexxsock_command(int fd, const char *command, long *rc,
                      char **result, rexxsock_setvar_fn *setvar,
                      void *ctx);

/* Serve the port called name: the listening socket, or -1 (another
 * live process has a port of that name, or the directory is not
 * usable). *id identifies the name, for the calls below. */
int  rexxsock_listen(const char *name, unsigned long *id);
/* Stop: close the socket and remove its name */
void rexxsock_unlisten(int fd, const char *name, unsigned long id);
/* Only remove its name, if it is still this socket's (id) */
void rexxsock_unlink(const char *name, unsigned long id);

/* The server's side of the protocol: read a command (0, or -1 at the
 * end of the connection; *command is malloc()ed), and send a variable
 * or the result (0, or -1 if the connection failed). */
int  rexxsock_read_command(int fd, char **command);
int  rexxsock_send_var(int fd, const char *name, const char *value,
                       long length);
int  rexxsock_send_result(int fd, long rc, const char *result);

#endif /* SHIM_REXXSOCK_H */
