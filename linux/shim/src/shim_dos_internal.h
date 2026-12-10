/* Internal interface of the dos.library shim (shim_dos.c, shim_dospath.c,
 * shim_system.c). Nothing in the original MoG sources includes this. */
#ifndef SHIM_DOS_INTERNAL_H
#define SHIM_DOS_INTERNAL_H
#include <proto/dos.h>

/* What an AmigaDOS name refers to */
enum shim_path_kind {
   SHIM_PATH_FILE,        /* an ordinary host file or directory         */
   SHIM_PATH_NIL,         /* NIL:  -> /dev/null                         */
   SHIM_PATH_CONSOLE,     /* CON:..., RAW:..., "*" -> the terminal       */
   SHIM_PATH_PLT          /* PLT: the HP-GL plotter device (AMIGA_PLT)   */
};

/* Translate an AmigaDOS name into a host path (see shim_dospath.c).
 * `creating`: the last component need not exist yet. Returns the kind,
 * or -1 with errno set (ENOENT, ENODEV, ENAMETOOLONG). */
int shim_dos_hostpath(const char *amiga, char *host, size_t hostsize,
                      int creating);

/* Translate an AmigaDOS command line (for Execute() and system()):
 * the command and any argument or redirection that names an AmigaDOS
 * device or assign ("mog:cpk", ">nil:", "s:file") becomes a quoted host
 * path; everything else is passed to /bin/sh unchanged. Returns a
 * malloc()ed string, or NULL with errno set. */
char *shim_dos_hostcommand(const char *amiga);

/* AmigaDOS (FFS international) case-insensitive name equality. */
int   shim_dos_name_equal(const char *a, const char *b);

/* Set the calling thread's IoErr() from an errno value. */
void  shim_dos_set_ioerr_errno(int err);
#endif
