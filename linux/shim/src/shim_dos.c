/* dos.library on POSIX: see <clib/dos_protos.h>.
 *
 * File handles. Open() returns a small handle number (1..SHIM_MAX_FILES),
 * an index into the table below, never a pointer: the original code keeps
 * file handles in 32-bit variables (e.g. routines/iff.c, "LONG file"),
 * which a 64-bit pointer would not survive. Each handle wraps POSIX file
 * descriptors; there is no stdio buffering, so reads, writes and seeks
 * mix freely, as AmigaDOS allows.
 *
 * Modes. MODE_OLDFILE opens an existing file read/write (read-only if it
 * is not writable); MODE_NEWFILE creates or truncates; MODE_READWRITE
 * opens or creates without truncating. Directories cannot be opened.
 *
 * Seek() follows AmigaDOS: it returns the previous position, and seeking
 * outside the file (before 0 or past the end) is an error
 * (ERROR_SEEK_ERROR), as are files over 2 GB (positions are LONG).
 *
 * Names are translated by shim_dospath.c (devices, assigns, "//",
 * case-insensitive matching). Errors set IoErr() to the AmigaDOS code
 * nearest the errno.
 *
 * PLT: stands for the PLT: handler (PLT/, a 68000 binary that printed
 * HP-GL on a Preferences printer). It is write-only; what is written
 * goes where $AMIGA_PLT says:
 *   unset or ""  a new file plot-YYYYMMDD-HHMMSS[-n].hpgl in the current
 *                directory (never an existing one);
 *   "|command"   the standard input of /bin/sh -c command, e.g.
 *                "|hp2xx -q -m pdf -f plot.pdf -" or "|lp -o raw";
 *                Close() waits for it;
 *   anything else a file (AmigaDOS or Linux name), created or truncated.
 * Where it went is reported on stderr when the handle is closed. */
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <limits.h>
#include <spawn.h>
#include <stdio.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
#include <SDL.h>
#include "shim_dos_internal.h"

extern char **environ;

#define SHIM_MAX_FILES  64

struct shim_file {
   int used;
   int rfd, wfd;          /* the same fd except for a console on stdin/out */
   int owns;              /* close the fds on Close()                      */
   int interactive;       /* a terminal: no seeking, reads return lines    */
   pid_t plt_pid;         /* PLT: piped to a command: its process, or 0    */
   char *plt_name;        /* PLT: where the plot went (malloc), or NULL    */
};

static struct shim_file files[SHIM_MAX_FILES + 1];   /* [0] = failure */
static pthread_mutex_t  files_lock = PTHREAD_MUTEX_INITIALIZER;
static __thread LONG    ioerr = 0;

/* ---------------------------------------------------------------- */
/* IoErr                                                             */
/* ---------------------------------------------------------------- */
static LONG amiga_error(int err, int writing)
{
   switch(err)
   {
   case 0:            return(0);
   case ENOENT:       return(ERROR_OBJECT_NOT_FOUND);
   case ENOTDIR:      return(ERROR_DIR_NOT_FOUND);
   case EEXIST:       return(ERROR_OBJECT_EXISTS);
   case EBUSY:
   case ETXTBSY:      return(ERROR_OBJECT_IN_USE);
   case EACCES:
   case EPERM:        return(writing ? ERROR_WRITE_PROTECTED
                                     : ERROR_READ_PROTECTED);
   case EROFS:        return(ERROR_DISK_WRITE_PROTECTED);
   case ENOSPC:
   case EDQUOT:       return(ERROR_DISK_FULL);
   case ENOMEM:
   case EMFILE:
   case ENFILE:       return(ERROR_NO_FREE_STORE);
   case EISDIR:       return(ERROR_OBJECT_WRONG_TYPE);
   case ENAMETOOLONG: return(ERROR_INVALID_COMPONENT_NAME);
   case ESPIPE:
   case EOVERFLOW:    return(ERROR_SEEK_ERROR);
   case ENODEV:
   case ENXIO:        return(ERROR_DEVICE_NOT_MOUNTED);
   case ENOTEMPTY:    return(ERROR_DIRECTORY_NOT_EMPTY);
   case EXDEV:        return(ERROR_RENAME_ACROSS_DEVICES);
   case ELOOP:        return(ERROR_TOO_MANY_LEVELS);
   case EFBIG:        return(ERROR_OBJECT_TOO_LARGE);
   default:           return(ERROR_ACTION_NOT_KNOWN);
   }
}

void shim_dos_set_ioerr_errno(int err)
{
   ioerr = amiga_error(err, 0);
}

LONG IoErr(void)
{
   return(ioerr);
}

LONG SetIoErr(LONG result)
{
   LONG old = ioerr;
   ioerr = result;
   return(old);
}

/* ---------------------------------------------------------------- */
/* Handle table                                                      */
/* ---------------------------------------------------------------- */
static BPTR new_handle(int rfd, int wfd, int owns)
{
   BPTR h;
   pthread_mutex_lock(&files_lock);
   for(h = 1; h <= SHIM_MAX_FILES; h++)
   {
      if(!files[h].used)
      {
         files[h].used        = 1;
         files[h].rfd         = rfd;
         files[h].wfd         = wfd;
         files[h].owns        = owns;
         files[h].interactive = isatty(rfd);
         files[h].plt_pid     = 0;
         files[h].plt_name    = NULL;
         pthread_mutex_unlock(&files_lock);
         return(h);
      }
   }
   pthread_mutex_unlock(&files_lock);
   ioerr = ERROR_NO_FREE_STORE;
   return(0);
}

/* A snapshot of handle `file`, or NULL (IoErr set) if it is not open. */
static struct shim_file *get_handle(BPTR file, struct shim_file *copy)
{
   int ok;
   pthread_mutex_lock(&files_lock);
   ok = file > 0 && file <= SHIM_MAX_FILES && files[file].used;
   if(ok) *copy = files[file];
   pthread_mutex_unlock(&files_lock);
   if(!ok) { ioerr = ERROR_INVALID_LOCK; return(NULL); }
   return(copy);
}

static BPTR console_handle(void)
{
   int fd = open("/dev/tty", O_RDWR | O_NOCTTY | O_CLOEXEC);
   BPTR h;
   if(fd < 0) return(new_handle(0, 1, 0));      /* no terminal: stdin/out */
   if(!(h = new_handle(fd, fd, 1))) close(fd);
   return(h);
}

/* ---------------------------------------------------------------- */
/* PLT:                                                              */
/* ---------------------------------------------------------------- */
static BPTR open_plt(LONG accessMode)
{
   const char *dest = getenv("AMIGA_PLT");
   char  path[PATH_MAX], *name = NULL;
   int   fd = -1;
   pid_t pid = 0;
   BPTR  h;

   if(accessMode == MODE_OLDFILE)            /* the handler only prints */
   {
      ioerr = ERROR_READ_PROTECTED;
      return(0);
   }
   if(dest && dest[0] == '|')
   {
      int   p[2];
      char *argv[4];
      posix_spawn_file_actions_t fa;
      if(pipe2(p, O_CLOEXEC)) { ioerr = amiga_error(errno, 1); return(0); }
      argv[0] = "sh"; argv[1] = "-c"; argv[2] = (char *)dest + 1; argv[3] = NULL;
      posix_spawn_file_actions_init(&fa);
      posix_spawn_file_actions_adddup2(&fa, p[0], 0);
      if(posix_spawn(&pid, "/bin/sh", &fa, NULL, argv, environ))
         pid = 0;
      posix_spawn_file_actions_destroy(&fa);
      close(p[0]);
      if(!pid) { close(p[1]); ioerr = ERROR_OBJECT_NOT_FOUND; return(0); }
      fd = p[1];
      name = strdup(dest + 1);
   }
   else if(dest && dest[0])
   {
      if(shim_dos_hostpath(dest, path, sizeof(path), 1) != SHIM_PATH_FILE)
      {
         ioerr = ERROR_OBJECT_WRONG_TYPE;
         return(0);
      }
      if((fd = open(path, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0666)) < 0)
      {
         ioerr = amiga_error(errno, 1);
         return(0);
      }
      name = strdup(path);
   }
   else
   {
      char   stamp[32];
      time_t t = time(NULL);
      int    i;
      strftime(stamp, sizeof(stamp), "%Y%m%d-%H%M%S", localtime(&t));
      for(i = 0; i < 100 && fd < 0; i++)
      {
         if(i) snprintf(path, sizeof(path), "plot-%s-%d.hpgl", stamp, i);
         else  snprintf(path, sizeof(path), "plot-%s.hpgl", stamp);
         fd = open(path, O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, 0666);
         if(fd < 0 && errno != EEXIST) break;
      }
      if(fd < 0) { ioerr = amiga_error(errno, 1); return(0); }
      name = strdup(path);
   }
   if(!(h = new_handle(fd, fd, 1)))
   {
      close(fd);
      if(pid) waitpid(pid, NULL, 0);
      free(name);
      return(0);
   }
   pthread_mutex_lock(&files_lock);
   files[h].plt_pid  = pid;
   files[h].plt_name = name;
   pthread_mutex_unlock(&files_lock);
   ioerr = 0;
   return(h);
}

/* ---------------------------------------------------------------- */
/* Open / Close                                                      */
/* ---------------------------------------------------------------- */
BPTR Open(CONST_STRPTR name, LONG accessMode)
{
   char        path[PATH_MAX];
   int         kind, fd, flags, writing;
   struct stat st;
   BPTR        h;

   switch(accessMode)
   {
   case MODE_OLDFILE:   flags = O_RDWR;                     writing = 0; break;
   case MODE_NEWFILE:   flags = O_RDWR | O_CREAT | O_TRUNC; writing = 1; break;
   case MODE_READWRITE: flags = O_RDWR | O_CREAT;           writing = 1; break;
   default:             ioerr = ERROR_ACTION_NOT_KNOWN;     return(0);
   }

   kind = shim_dos_hostpath(name, path, sizeof(path), writing);
   if(kind < 0) { ioerr = amiga_error(errno, writing); return(0); }
   if(kind == SHIM_PATH_CONSOLE) return(console_handle());
   if(kind == SHIM_PATH_PLT) return(open_plt(accessMode));
   if(kind == SHIM_PATH_NIL) strcpy(path, "/dev/null");

   fd = open(path, flags | O_CLOEXEC, 0666);
   if(fd < 0 && accessMode == MODE_OLDFILE &&
      (errno == EACCES || errno == EROFS || errno == EISDIR))
      fd = open(path, O_RDONLY | O_CLOEXEC);      /* read-only file */
   if(fd < 0) { ioerr = amiga_error(errno, writing); return(0); }

   if(fstat(fd, &st) == 0 && S_ISDIR(st.st_mode))
   {
      close(fd);
      ioerr = ERROR_OBJECT_WRONG_TYPE;
      return(0);
   }
   if(!(h = new_handle(fd, fd, 1))) { close(fd); return(0); }
   ioerr = 0;
   return(h);
}

LONG Close(BPTR file)
{
   struct shim_file f;
   int ok = 1;

   if(!get_handle(file, &f)) return(DOSFALSE);
   pthread_mutex_lock(&files_lock);
   files[file].used = 0;
   pthread_mutex_unlock(&files_lock);
   if(f.owns)
   {
      if(close(f.rfd)) ok = 0;
      if(f.wfd != f.rfd && close(f.wfd)) ok = 0;
   }
   if(!ok) ioerr = amiga_error(errno, 1);
   if(f.plt_pid)
   {
      int status;
      while(waitpid(f.plt_pid, &status, 0) < 0 && errno == EINTR)
         ;
      if(WIFEXITED(status) && WEXITSTATUS(status) == 0)
         fprintf(stderr, "amigashim: PLT: plot sent to \"%s\"\n", f.plt_name);
      else
      {
         fprintf(stderr, "amigashim: PLT: \"%s\" failed\n", f.plt_name);
         ioerr = ERROR_WRITE_PROTECTED;
         ok = 0;
      }
   }
   else if(f.plt_name)
      fprintf(stderr, "amigashim: PLT: plot written to %s\n", f.plt_name);
   free(f.plt_name);
   if(!ok) return(DOSFALSE);
   return(DOSTRUE);
}

BPTR Input(void)
{
   static BPTR in = 0;
   if(!in) in = new_handle(0, 0, 0);
   return(in);
}

BPTR Output(void)
{
   static BPTR out = 0;
   if(!out) out = new_handle(1, 1, 0);
   return(out);
}

LONG IsInteractive(BPTR file)
{
   struct shim_file f;
   return(get_handle(file, &f) && f.interactive ? DOSTRUE : DOSFALSE);
}

/* ---------------------------------------------------------------- */
/* Read / Write / Seek                                               */
/* ---------------------------------------------------------------- */
LONG Read(BPTR file, APTR buffer, LONG length)
{
   struct shim_file f;
   LONG    got = 0;
   ssize_t n;

   if(!get_handle(file, &f)) return(-1);
   if(length < 0) { ioerr = ERROR_ACTION_NOT_KNOWN; return(-1); }
   while(got < length)
   {
      n = read(f.rfd, (char *)buffer + got, (size_t)(length - got));
      if(n < 0 && errno == EINTR) continue;
      if(n < 0) { ioerr = amiga_error(errno, 0); return(got ? got : -1); }
      if(n == 0) break;                                  /* end of file */
      got += (LONG)n;
      if(f.interactive) break;                      /* a line at a time */
   }
   return(got);
}

LONG Write(BPTR file, CONST_STRPTR buffer, LONG length)
{
   struct shim_file f;
   LONG    put = 0;
   ssize_t n;

   if(!get_handle(file, &f)) return(-1);
   if(length < 0) { ioerr = ERROR_ACTION_NOT_KNOWN; return(-1); }
   while(put < length)
   {
      n = write(f.wfd, buffer + put, (size_t)(length - put));
      if(n < 0 && errno == EINTR) continue;
      if(n < 0) { ioerr = amiga_error(errno, 1); return(-1); }
      put += (LONG)n;
   }
   return(put);
}

LONG Seek(BPTR file, LONG position, LONG offset)
{
   struct shim_file f;
   struct stat st;
   off_t  old, base, target;

   if(!get_handle(file, &f)) return(-1);
   if(f.interactive || (old = lseek(f.rfd, 0, SEEK_CUR)) < 0 ||
      fstat(f.rfd, &st) < 0)
   {
      ioerr = ERROR_SEEK_ERROR;
      return(-1);
   }
   switch(offset)
   {
   case OFFSET_BEGINNING: base = 0;          break;
   case OFFSET_CURRENT:   base = old;        break;
   case OFFSET_END:       base = st.st_size; break;
   default:               ioerr = ERROR_ACTION_NOT_KNOWN; return(-1);
   }
   target = base + position;
   if(old > 0x7FFFFFFF || target < 0 || target > 0x7FFFFFFF ||
      (S_ISREG(st.st_mode) && target > st.st_size) ||
      lseek(f.rfd, target, SEEK_SET) < 0)
   {
      ioerr = ERROR_SEEK_ERROR;
      return(-1);
   }
   return((LONG)old);
}

/* ---------------------------------------------------------------- */
/* Files, time and commands                                          */
/* ---------------------------------------------------------------- */
LONG DeleteFile(CONST_STRPTR name)
{
   char path[PATH_MAX];
   int  kind = shim_dos_hostpath(name, path, sizeof(path), 0);
   if(kind != SHIM_PATH_FILE)
   {
      ioerr = kind < 0 ? amiga_error(errno, 1) : ERROR_OBJECT_WRONG_TYPE;
      return(DOSFALSE);
   }
   /* AmigaDOS deletes files and empty directories alike */
   if(unlink(path) && !((errno == EISDIR || errno == EPERM) && !rmdir(path)))
   {
      ioerr = amiga_error(errno, 1);
      return(DOSFALSE);
   }
   return(DOSTRUE);
}

LONG Rename(CONST_STRPTR oldName, CONST_STRPTR newName)
{
   char from[PATH_MAX], to[PATH_MAX];
   int  k1, k2;

   errno = 0;
   k1 = shim_dos_hostpath(oldName, from, sizeof(from), 0);
   k2 = k1 == SHIM_PATH_FILE ? shim_dos_hostpath(newName, to, sizeof(to), 1)
                             : k1;
   if(k1 != SHIM_PATH_FILE || k2 != SHIM_PATH_FILE)
   {
      ioerr = errno ? amiga_error(errno, 1) : ERROR_OBJECT_WRONG_TYPE;
      return(DOSFALSE);
   }
   /* A change of case only ("foo" -> "Foo"): `to` has been matched to
    * the existing object itself; use the new name as written. */
   {
      struct stat a, b;
      if(stat(from, &a) == 0 && stat(to, &b) == 0 &&
         a.st_dev == b.st_dev && a.st_ino == b.st_ino)
      {
         const char *want = newName + strlen(newName), *base;
         char       *slash = strrchr(to, '/');
         while(want > newName && want[-1] != '/' && want[-1] != ':') want--;
         base = slash ? slash + 1 : to;
         if(strlen(want) != strlen(base) || !shim_dos_name_equal(want, base))
         {
            ioerr = ERROR_OBJECT_EXISTS;     /* another name for it */
            return(DOSFALSE);
         }
         memcpy((char *)base, want, strlen(want));
         if(rename(from, to)) { ioerr = amiga_error(errno, 1); return(DOSFALSE); }
         return(DOSTRUE);
      }
   }
   /* AmigaDOS never replaces an existing object */
   if(renameat2(AT_FDCWD, from, AT_FDCWD, to, RENAME_NOREPLACE))
   {
      ioerr = amiga_error(errno, 1);
      return(DOSFALSE);
   }
   return(DOSTRUE);
}

/* Delay: timeout ticks (1/50 s) with SDL_Delay, which sleeps through
 * signals; like timer.device's DoIO waits (shim_timer.c) */
void Delay(LONG timeout)
{
   if(timeout <= 0) return;
   SDL_Delay((Uint32)timeout * (1000u / TICKS_PER_SECOND));
}

/* Run an AmigaDOS command line through /bin/sh. input/output (0 = the
 * current ones) become the command's stdin/stdout. Returns DOSTRUE if
 * the command could be run, as AmigaDOS does; its own return code is
 * not reported. */
LONG Execute(CONST_STRPTR string, BPTR input, BPTR output)
{
   struct shim_file in, out;
   posix_spawn_file_actions_t fa;
   char  *cmd, *argv[4];
   pid_t  pid;
   int    status, rc;

   memset(&in, 0, sizeof(in));
   memset(&out, 0, sizeof(out));
   if((input  && !get_handle(input,  &in)) ||
      (output && !get_handle(output, &out)))
      return(DOSFALSE);
   if(!(cmd = shim_dos_hostcommand(string)))
   {
      ioerr = amiga_error(errno, 0);
      return(DOSFALSE);
   }
   argv[0] = "sh"; argv[1] = "-c"; argv[2] = cmd; argv[3] = NULL;
   posix_spawn_file_actions_init(&fa);
   if(input)  posix_spawn_file_actions_adddup2(&fa, in.rfd,  0);
   if(output) posix_spawn_file_actions_adddup2(&fa, out.wfd, 1);
   rc = posix_spawn(&pid, "/bin/sh", &fa, NULL, argv, environ);
   posix_spawn_file_actions_destroy(&fa);
   free(cmd);
   if(rc) { ioerr = amiga_error(rc, 0); return(DOSFALSE); }
   while(waitpid(pid, &status, 0) < 0 && errno == EINTR)
      ;
   return(DOSTRUE);
}

/* ================================================================ */
/* Locks, Examine/ExNext, CurrentDir                                 */
/* ================================================================ */
/* A lock is a handle number from LOCK_BASE up (so a file handle passed
 * by mistake is caught) indexing this table. Each holds an O_PATH file
 * descriptor on the object, which keeps referring to it even if it is
 * renamed, as an Amiga lock does.
 *
 * Lock conflicts follow AmigaDOS, among this process's own locks: an
 * EXCLUSIVE_LOCK needs the object unlocked, and a SHARED_LOCK fails on
 * an exclusively locked object (ERROR_OBJECT_IN_USE). Other processes
 * and Open() do not take part.
 *
 * CurrentDir() changes the process's working directory (fchdir), which
 * is what relative names are resolved against. Lock 0 stands for the
 * directory the program started in. As on the Amiga, the lock passed in
 * now belongs to the system, and the old one returned belongs to the
 * caller; threads share one current directory (on the Amiga it is per
 * process). */
#define LOCK_BASE   0x4000
#define MAX_LOCKS   128

/* 64-bit invariant: every BPTR the shim hands out (file handles 1..64,
 * locks 0x4000..0x407F) is a small positive number, so it survives being
 * kept in 32 bits. The original code relies on this: routines/iff.c calls
 * Open() with no prototype (so as returning int) and keeps the result in
 * a LONG. Never make a BPTR a pointer. */
_Static_assert(SHIM_MAX_FILES < LOCK_BASE, "file and lock handles overlap");
_Static_assert(LOCK_BASE + MAX_LOCKS <= 0x7FFF,
               "BPTR handles must fit in 15 bits (int, LONG, WORD-safe)");

struct shim_lock {
   int    used;
   int    fd;               /* O_PATH                                   */
   LONG   type;             /* SHARED_LOCK / EXCLUSIVE_LOCK              */
   dev_t  dev;
   ino_t  ino;
   int    isdir;
   char   name[108];        /* the object's own name, for Examine()      */
   DIR   *scan;             /* ExNext() position, set up by Examine()    */
};

static struct shim_lock locks[MAX_LOCKS];
static BPTR             current_dir = 0;
static int              start_dir_fd = -1;

/* The directory the program started in: what lock 0 stands for.
 * Recorded when the program is loaded, before main() can chdir(). */
__attribute__((constructor))
static void record_start_dir(void)
{
   start_dir_fd = open(".", O_PATH | O_DIRECTORY | O_CLOEXEC);
}

/* Caller holds files_lock. */
static int start_dir_locked(void)
{
   if(start_dir_fd < 0)
      start_dir_fd = open(".", O_PATH | O_DIRECTORY | O_CLOEXEC);
   return(start_dir_fd);
}

static struct shim_lock *lock_of(BPTR lock)
{
   LONG i = (LONG)lock - LOCK_BASE;
   if(i < 0 || i >= MAX_LOCKS || !locks[i].used) return(NULL);
   return(&locks[i]);
}

/* Basename of a host path for fib_FileName ("" for "/"). */
static void object_name(const char *path, char *out, size_t size)
{
   const char *p = path + strlen(path);
   while(p > path && p[-1] == '/') p--;              /* trailing slashes */
   {
      const char *end = p;
      while(p > path && p[-1] != '/') p--;
      snprintf(out, size, "%.*s", (int)(end - p), p);
   }
   if(!strcmp(out, ".") || !strcmp(out, ".."))
   {
      char real[PATH_MAX];
      if(realpath(path, real)) object_name(real, out, size);
   }
}

static BPTR new_lock(int fd, LONG type, const char *path)
{
   struct stat st;
   int i;

   if(fstat(fd, &st)) { ioerr = amiga_error(errno, 0); close(fd); return(0); }
   pthread_mutex_lock(&files_lock);
   for(i = 0; i < MAX_LOCKS; i++)          /* AmigaDOS lock conflicts */
   {
      if(locks[i].used && locks[i].dev == st.st_dev &&
         locks[i].ino == st.st_ino &&
         (type == EXCLUSIVE_LOCK || locks[i].type == EXCLUSIVE_LOCK))
      {
         pthread_mutex_unlock(&files_lock);
         close(fd);
         ioerr = ERROR_OBJECT_IN_USE;
         return(0);
      }
   }
   for(i = 0; i < MAX_LOCKS && locks[i].used; i++)
      ;
   if(i == MAX_LOCKS)
   {
      pthread_mutex_unlock(&files_lock);
      close(fd);
      ioerr = ERROR_NO_FREE_STORE;
      return(0);
   }
   memset(&locks[i], 0, sizeof(locks[i]));
   locks[i].used  = 1;
   locks[i].fd    = fd;
   locks[i].type  = type;
   locks[i].dev   = st.st_dev;
   locks[i].ino   = st.st_ino;
   locks[i].isdir = S_ISDIR(st.st_mode);
   object_name(path, locks[i].name, sizeof(locks[i].name));
   pthread_mutex_unlock(&files_lock);
   ioerr = 0;
   return(LOCK_BASE + i);
}

BPTR Lock(CONST_STRPTR name, LONG type)
{
   char path[PATH_MAX];
   int  kind, fd;

   if(type != SHARED_LOCK && type != EXCLUSIVE_LOCK)
   {
      ioerr = ERROR_ACTION_NOT_KNOWN;
      return(0);
   }
   kind = shim_dos_hostpath(name, path, sizeof(path), 0);
   if(kind < 0) { ioerr = amiga_error(errno, 0); return(0); }
   if(kind != SHIM_PATH_FILE)          /* NIL:, CON: cannot be locked */
   {
      ioerr = ERROR_OBJECT_WRONG_TYPE;
      return(0);
   }
   if((fd = open(path, O_PATH | O_CLOEXEC)) < 0)
   {
      ioerr = amiga_error(errno, 0);
      return(0);
   }
   return(new_lock(fd, type, path));
}

BPTR DupLock(BPTR lock)
{
   struct shim_lock *l;
   char  name[108];
   int   fd;
   LONG  type;

   if(!lock)                    /* DupLock(0): the starting directory */
   {
      char path[PATH_MAX], link[64];
      ssize_t n;
      pthread_mutex_lock(&files_lock);
      fd = start_dir_locked();
      fd = fd >= 0 ? fcntl(fd, F_DUPFD_CLOEXEC, 0) : -1;
      pthread_mutex_unlock(&files_lock);
      if(fd < 0) { ioerr = amiga_error(errno, 0); return(0); }
      snprintf(link, sizeof(link), "/proc/self/fd/%d", fd);
      n = readlink(link, path, sizeof(path) - 1);
      path[n > 0 ? n : 0] = '\0';
      return(new_lock(fd, SHARED_LOCK, n > 0 ? path : "."));
   }
   pthread_mutex_lock(&files_lock);
   l = lock_of(lock);
   fd = l ? fcntl(l->fd, F_DUPFD_CLOEXEC, 0) : -1;
   type = l ? l->type : 0;
   if(l) memcpy(name, l->name, sizeof(name));
   pthread_mutex_unlock(&files_lock);
   if(!l) { ioerr = ERROR_INVALID_LOCK; return(0); }
   if(type == EXCLUSIVE_LOCK)  { close(fd); ioerr = ERROR_OBJECT_IN_USE; return(0); }
   if(fd < 0) { ioerr = amiga_error(errno, 0); return(0); }
   return(new_lock(fd, SHARED_LOCK, name));
}

void UnLock(BPTR lock)
{
   struct shim_lock *l;
   if(!lock) return;
   pthread_mutex_lock(&files_lock);
   if((l = lock_of(lock)) != NULL)
   {
      if(l->scan) closedir(l->scan);
      close(l->fd);
      l->used = 0;
   }
   pthread_mutex_unlock(&files_lock);
   if(!l) ioerr = ERROR_INVALID_LOCK;
}

/* Seconds since the epoch -> AmigaDOS DateStamp in local time. */
static void to_datestamp(const struct timespec *t, struct DateStamp *ds)
{
   struct tm tm;
   time_t    secs = t->tv_sec;
   long long local;

   localtime_r(&secs, &tm);
   local = (long long)secs + tm.tm_gmtoff - 252460800LL;  /* 1970 -> 1978 */
   if(local < 0) local = 0;
   ds->ds_Days   = (LONG)(local / 86400);
   ds->ds_Minute = (LONG)((local % 86400) / 60);
   ds->ds_Tick   = (LONG)((local % 60) * TICKS_PER_SECOND +
                          t->tv_nsec / (1000000000L / TICKS_PER_SECOND));
}

/* POSIX mode -> fib_Protection. Owner RWED are active-low; group and
 * other RWED active-high. Delete follows write. */
static LONG to_protection(mode_t m)
{
   LONG p = 0;
   if(!(m & S_IRUSR)) p |= FIBF_READ;
   if(!(m & S_IWUSR)) p |= FIBF_WRITE | FIBF_DELETE;
   if(!(m & S_IXUSR)) p |= FIBF_EXECUTE;
   if(m & S_IRGRP) p |= FIBF_GRP_READ;
   if(m & S_IWGRP) p |= FIBF_GRP_WRITE | FIBF_GRP_DELETE;
   if(m & S_IXGRP) p |= FIBF_GRP_EXECUTE;
   if(m & S_IROTH) p |= FIBF_OTR_READ;
   if(m & S_IWOTH) p |= FIBF_OTR_WRITE | FIBF_OTR_DELETE;
   if(m & S_IXOTH) p |= FIBF_OTR_EXECUTE;
   return(p);
}

static void fill_fib(struct FileInfoBlock *fib, const char *name,
                     const struct stat *st, int dangling, int isroot)
{
   memset(fib, 0, sizeof(*fib));
   fib->fib_DiskKey      = (LONG)st->st_ino;
   fib->fib_DirEntryType = dangling            ? ST_SOFTLINK :
                           isroot              ? ST_ROOT :
                           S_ISDIR(st->st_mode) ? ST_USERDIR : ST_FILE;
   fib->fib_EntryType    = fib->fib_DirEntryType;
   snprintf(fib->fib_FileName, sizeof(fib->fib_FileName), "%s", name);
   fib->fib_Protection   = to_protection(st->st_mode);
   fib->fib_Size         = S_ISDIR(st->st_mode) ? 0 :
                           st->st_size > 0x7FFFFFFF ? 0x7FFFFFFF
                                                    : (LONG)st->st_size;
   fib->fib_NumBlocks    = (LONG)((fib->fib_Size + 511) / 512);
   to_datestamp(&st->st_mtim, &fib->fib_Date);
   fib->fib_OwnerUID     = (UWORD)st->st_uid;
   fib->fib_OwnerGID     = (UWORD)st->st_gid;
}

LONG Examine(BPTR lock, struct FileInfoBlock *fib)
{
   struct shim_lock *l;
   struct stat st;
   int    ok = 0, err = 0;

   if(!fib) { ioerr = ERROR_REQUIRED_ARG_MISSING; return(DOSFALSE); }
   if(!lock)                                /* the starting directory */
   {
      BPTR cur = DupLock(0);
      LONG r;
      if(!cur) return(DOSFALSE);
      r = Examine(cur, fib);
      UnLock(cur);
      return(r);
   }
   pthread_mutex_lock(&files_lock);
   if((l = lock_of(lock)) != NULL)
   {
      if(fstat(l->fd, &st) == 0)
      {
         struct stat root;
         int isroot = stat("/", &root) == 0 &&
                      root.st_dev == st.st_dev && root.st_ino == st.st_ino;
         fill_fib(fib, l->name, &st, 0, isroot);
         ok = 1;
         /* Start (or restart) the directory scan for ExNext() */
         if(l->scan) { closedir(l->scan); l->scan = NULL; }
         if(l->isdir)
         {
            int dfd = openat(l->fd, ".", O_RDONLY | O_DIRECTORY | O_CLOEXEC);
            if(dfd >= 0 && !(l->scan = fdopendir(dfd))) close(dfd);
         }
      }
      else err = errno;
   }
   pthread_mutex_unlock(&files_lock);
   if(!l)  { ioerr = ERROR_INVALID_LOCK;      return(DOSFALSE); }
   if(!ok) { ioerr = amiga_error(err, 0);      return(DOSFALSE); }
   ioerr = 0;
   return(DOSTRUE);
}

/* The next entry of the directory Examine()d last on this lock ("." and
 * ".." are not shown; Linux dot files are). Entries are as the
 * directory holds them: links are followed, dangling ones are
 * ST_SOFTLINK. At the end: DOSFALSE, ERROR_NO_MORE_ENTRIES. */
LONG ExNext(BPTR lock, struct FileInfoBlock *fib)
{
   struct shim_lock *l;
   struct dirent *de;
   struct stat st;
   int    found = 0;

   if(!fib) { ioerr = ERROR_REQUIRED_ARG_MISSING; return(DOSFALSE); }
   pthread_mutex_lock(&files_lock);
   if((l = lock_of(lock)) != NULL && l->scan)
   {
      while((de = readdir(l->scan)) != NULL)
      {
         int dfd = dirfd(l->scan), dangling = 0;
         if(!strcmp(de->d_name, ".") || !strcmp(de->d_name, "..")) continue;
         if(fstatat(dfd, de->d_name, &st, 0))
         {
            if(fstatat(dfd, de->d_name, &st, AT_SYMLINK_NOFOLLOW)) continue;
            dangling = 1;
         }
         fill_fib(fib, de->d_name, &st, dangling, 0);
         found = 1;
         break;
      }
   }
   pthread_mutex_unlock(&files_lock);
   if(!l) { ioerr = ERROR_INVALID_LOCK; return(DOSFALSE); }
   if(!found) { ioerr = ERROR_NO_MORE_ENTRIES; return(DOSFALSE); }
   ioerr = 0;
   return(DOSTRUE);
}

BPTR CurrentDir(BPTR lock)
{
   struct shim_lock *l;
   BPTR old;
   int  fd = -1;

   pthread_mutex_lock(&files_lock);
   if(!lock) fd = start_dir_locked();
   else if((l = lock_of(lock)) != NULL && l->isdir) fd = l->fd;
   if(fd >= 0 && fchdir(fd) == 0)
   {
      old = current_dir;
      current_dir = lock;
   }
   else
   {
      ioerr = fd < 0 ? ERROR_OBJECT_WRONG_TYPE : amiga_error(errno, 0);
      old = current_dir;           /* unchanged; the Amiga cannot fail */
   }
   pthread_mutex_unlock(&files_lock);
   return(old);
}
