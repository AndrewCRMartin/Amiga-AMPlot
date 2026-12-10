/* AmigaDOS names -> host paths.
 *
 *   NIL:                 /dev/null
 *   CON:..., RAW:..., *  the terminal (the window spec after CON: is
 *                        ignored)
 *   NAME:rest            assign or volume NAME. Looked up in the
 *                        environment as AMIGA_ASSIGN_<NAME> (upper case,
 *                        other characters as '_'); several directories
 *                        may be given, separated by ':', like a
 *                        multi-directory assign. Defaults when unset:
 *                          PROGDIR:  the directory of the executable
 *                          T:, RAM:  $TMPDIR, else /tmp
 *                          others    $AMIGA_ROOT/<NAME>, where AMIGA_ROOT
 *                                    defaults to ~/.config/amiga
 *                                    (e.g. s:mog.def ->
 *                                     ~/.config/amiga/S/mog.def)
 *                        PRT:, PAR:, SER: have no default (ENODEV).
 *   :rest                root of the current volume: /rest
 *   a/b                  relative to the current directory
 *   /x/y                 a host absolute path. (On AmigaDOS a leading
 *                        "/" means the parent directory; the port follows
 *                        the Linux convention, which users will type.)
 *   a//b, x:/b           an empty component means the parent: a/../b
 *
 * AmigaDOS names are case-insensitive. Each component that does not exist
 * exactly as written is matched case-insensitively against its directory,
 * so "S:MoG.def" finds ~/.config/amiga/S/mog.def. */
#include <dirent.h>
#include <errno.h>
#include <limits.h>
#include <sys/stat.h>
#include <unistd.h>
#include "shim_dos_internal.h"

static int exists(const char *path)
{
   struct stat st;
   return(lstat(path, &st) == 0);
}

/* AmigaDOS name comparison, as FFS in international mode: ASCII letters
 * and the Latin-1 letters U+00C0-U+00DE (except U+00D7, the
 * multiplication sign) fold to lower case. Host names are UTF-8, where
 * those letters are the 2-byte sequences C3 80..C3 9E / C3 A0..C3 BE, so
 * a match always has the same byte length and can be copied in place. */
static int fold_at(const unsigned char *s, int *len)
{
   if(s[0] == 0xC3 && s[1] >= 0x80 && s[1] <= 0xBF)
   {
      *len = 2;
      if(s[1] <= 0x9E && s[1] != 0x97) return(0xE0 + (s[1] - 0x80));
      return(0xC0 + (s[1] - 0x80));
   }
   *len = 1;
   return(tolower(s[0]) < 0x80 ? tolower(s[0]) : 0x100 + s[0]);
}

int shim_dos_name_equal(const char *a, const char *b)
{
   const unsigned char *p = (const unsigned char *)a,
                       *q = (const unsigned char *)b;
   while(*p && *q)
   {
      int lp, lq;
      if(fold_at(p, &lp) != fold_at(q, &lq) || lp != lq) return(0);
      p += lp; q += lq;
   }
   return(*p == *q);
}

/* Case-insensitive fix-up of `path` in place, component by component.
 * A component that exists as written is kept (so on a Linux directory
 * holding both "foo" and "FOO", "FOO" opens "FOO"); otherwise the
 * matching names are looked up and the smallest by strcmp() is taken, so
 * the choice does not depend on directory order. Stops at the first
 * component that matches nothing (open() then reports it). */
static void match_case(char *path)
{
   char *start = path, *slash;

   while(*start == '/') start++;
   while(*start)
   {
      char save;
      slash = strchr(start, '/');
      if(!slash) slash = start + strlen(start);
      save = *slash; *slash = '\0';

      if(strcmp(start, ".") && strcmp(start, "..") && !exists(path))
      {
         DIR           *dir;
         struct dirent *de;
         char           sep = '\0';
         const char    *dirname = ".";
         char           best[NAME_MAX + 1] = "";
         size_t         n = strlen(start);

         if(start > path)                    /* parent = path[0..start-1) */
         {
            sep = start[-1];
            start[-1] = '\0';
            dirname = (start - 1 == path) ? "/" : path;
         }
         if((dir = opendir(dirname)) != NULL)
         {
            while((de = readdir(dir)) != NULL)
               if(strlen(de->d_name) == n &&
                  shim_dos_name_equal(de->d_name, start) &&
                  (!best[0] || strcmp(de->d_name, best) < 0))
                  strcpy(best, de->d_name);
            closedir(dir);
         }
         if(start > path) start[-1] = sep;
         if(!best[0]) { *slash = save; return; }
         memcpy(start, best, n);
      }
      *slash = save;
      if(!save) return;
      start = slash + 1;
      while(*start == '/') start++;
   }
}

/* Append the AmigaDOS relative path `rest` to `out` (which holds a base
 * directory, or is empty for "current directory"). Empty components mean
 * "parent"; a trailing '/' means nothing. */
static int append_amiga_path(char *out, size_t outsize, const char *rest)
{
   size_t len = strlen(out);
   const char *p = rest;

   while(*p)
   {
      const char *slash = strchr(p, '/');
      size_t      n = slash ? (size_t)(slash - p) : strlen(p);
      const char *comp = p;

      if(n == 0)
      {
         if(!slash) break;
         comp = ".."; n = 2;                  /* "//" or leading "/" */
      }
      if(len + (len ? 1 : 0) + n + 1 > outsize) { errno = ENAMETOOLONG; return(-1); }
      if(len && out[len-1] != '/') out[len++] = '/';
      memcpy(out + len, comp, n);
      len += n;
      out[len] = '\0';
      if(!slash) break;
      p = slash + 1;
   }
   return(0);
}

static int copy_str(char *out, size_t outsize, const char *s)
{
   if(strlen(s) + 1 > outsize) { errno = ENAMETOOLONG; return(-1); }
   strcpy(out, s);
   return(0);
}

/* Directory list for assign NAME (':'-separated), in buf. */
static int assign_dirs(const char *name, size_t namelen, char *buf,
                       size_t bufsize)
{
   char        var[64] = "AMIGA_ASSIGN_", up[48];
   const char *val, *home, *root;
   size_t      i;

   if(namelen >= sizeof(up)) { errno = ENAMETOOLONG; return(-1); }
   for(i = 0; i < namelen; i++)
   {
      unsigned char c = (unsigned char)name[i];
      up[i] = isalnum(c) ? (char)toupper(c) : '_';
   }
   up[namelen] = '\0';
   strcat(var, up);

   if((val = getenv(var)) != NULL && *val)
      return(copy_str(buf, bufsize, val));

   if(!strcmp(up, "PROGDIR"))
   {
      ssize_t n = readlink("/proc/self/exe", buf, bufsize - 1);
      char   *slash;
      if(n <= 0) return(copy_str(buf, bufsize, "."));
      buf[n] = '\0';
      if((slash = strrchr(buf, '/')) != NULL) *(slash == buf ? slash+1 : slash) = '\0';
      return(0);
   }
   if(!strcmp(up, "T") || !strcmp(up, "RAM"))
   {
      const char *tmp = getenv("TMPDIR");
      return(copy_str(buf, bufsize, tmp && *tmp ? tmp : "/tmp"));
   }
   if(!strcmp(up, "PRT") || !strcmp(up, "PAR") || !strcmp(up, "SER"))
   {
      errno = ENODEV;                   /* no default for real devices */
      return(-1);
   }
   if((root = getenv("AMIGA_ROOT")) != NULL && *root)
      return(snprintf(buf, bufsize, "%s/%s", root, up) < (int)bufsize
             ? 0 : (errno = ENAMETOOLONG, -1));
   if((home = getenv("XDG_CONFIG_HOME")) != NULL && *home)
      return(snprintf(buf, bufsize, "%s/amiga/%s", home, up) < (int)bufsize
             ? 0 : (errno = ENAMETOOLONG, -1));
   if((home = getenv("HOME")) != NULL && *home)
      return(snprintf(buf, bufsize, "%s/.config/amiga/%s", home, up) < (int)bufsize
             ? 0 : (errno = ENAMETOOLONG, -1));
   errno = ENODEV;
   return(-1);
}

/* Is the parent directory of `path` present? */
static int parent_exists(const char *path)
{
   char  tmp[PATH_MAX];
   char *slash;
   if(copy_str(tmp, sizeof(tmp), path)) return(0);
   if(!(slash = strrchr(tmp, '/'))) return(1);         /* current dir */
   if(slash == tmp) return(1);                         /* "/"         */
   *slash = '\0';
   return(exists(tmp));
}

int shim_dos_hostpath(const char *amiga, char *host, size_t hostsize,
                      int creating)
{
   const char *colon, *slash;

   if(!amiga || !host || hostsize == 0) { errno = EINVAL; return(-1); }
   host[0] = '\0';

   if(!strcmp(amiga, "*")) return(SHIM_PATH_CONSOLE);

   colon = strchr(amiga, ':');
   slash = strchr(amiga, '/');
   if(colon && (!slash || colon < slash))
   {
      size_t      n = (size_t)(colon - amiga);
      const char *rest = colon + 1;
      char        dirs[PATH_MAX], first[PATH_MAX];
      char       *d, *save = NULL;

      if(n == 0)                                 /* ":rest" = volume root */
      {
         if(copy_str(host, hostsize, "/")) return(-1);
         if(append_amiga_path(host, hostsize, rest)) return(-1);
         match_case(host);
         return(SHIM_PATH_FILE);
      }
      if(n == 3 && !strncasecmp(amiga, "NIL", 3)) return(SHIM_PATH_NIL);
      if(n == 3 && !strncasecmp(amiga, "PLT", 3)) return(SHIM_PATH_PLT);
      if((n == 3 && !strncasecmp(amiga, "CON", 3)) ||
         (n == 3 && !strncasecmp(amiga, "RAW", 3)))
         return(SHIM_PATH_CONSOLE);

      if(assign_dirs(amiga, n, dirs, sizeof(dirs))) return(-1);

      /* Multi-directory assign: the first directory where the object
       * exists (or, when creating, whose target directory exists). */
      first[0] = '\0';
      for(d = strtok_r(dirs, ":", &save); d; d = strtok_r(NULL, ":", &save))
      {
         if(copy_str(host, hostsize, d)) return(-1);
         if(append_amiga_path(host, hostsize, rest)) return(-1);
         match_case(host);
         if(!first[0]) copy_str(first, sizeof(first), host);
         if(exists(host) || (creating && parent_exists(host)))
            return(SHIM_PATH_FILE);
      }
      /* Nothing found: report the first candidate; open() gives ENOENT */
      if(copy_str(host, hostsize, first)) return(-1);
      return(SHIM_PATH_FILE);
   }

   /* No device: host-absolute (leading '/') or relative */
   if(amiga[0] == '/')
   {
      if(copy_str(host, hostsize, "/")) return(-1);
      while(*amiga == '/') amiga++;
   }
   if(append_amiga_path(host, hostsize, amiga)) return(-1);
   if(!host[0] && copy_str(host, hostsize, ".")) return(-1);
   match_case(host);
   return(SHIM_PATH_FILE);
}

/* ---------------------------------------------------------------- */
/* Command lines                                                     */
/* ---------------------------------------------------------------- */
struct strbuf { char *s; size_t len, cap; };

static int sb_add(struct strbuf *b, const char *s, size_t n)
{
   if(b->len + n + 1 > b->cap)
   {
      size_t cap = (b->cap ? b->cap : 64);
      char  *p;
      while(b->len + n + 1 > cap) cap *= 2;
      if(!(p = realloc(b->s, cap))) return(-1);
      b->s = p; b->cap = cap;
   }
   memcpy(b->s + b->len, s, n);
   b->len += n;
   b->s[b->len] = '\0';
   return(0);
}

/* Append s in single quotes, for /bin/sh. */
static int sb_add_quoted(struct strbuf *b, const char *s)
{
   if(sb_add(b, "'", 1)) return(-1);
   for(; *s; s++)
      if(*s == '\'' ? sb_add(b, "'\\''", 4) : sb_add(b, s, 1)) return(-1);
   return(sb_add(b, "'", 1));
}

/* "NAME:..." with a plausible device/assign name (not "http://"). */
static int looks_amiga(const char *s)
{
   const char *colon = strchr(s, ':'), *p;
   if(!colon || colon == s) return(0);
   for(p = s; p < colon; p++)
      if(!isalnum((unsigned char)*p) && *p != '_' && *p != '.' && *p != '-')
         return(0);
   return(strncmp(colon + 1, "//", 2) != 0);
}

char *shim_dos_hostcommand(const char *amiga)
{
   struct strbuf b = { NULL, 0, 0 };
   const char   *p = amiga;

   if(!amiga) { errno = EINVAL; return(NULL); }
   if(sb_add(&b, "", 0)) goto NOMEM;

   while(*p)
   {
      const char *start = p, *word;
      char        tok[PATH_MAX], host[PATH_MAX];
      size_t      prefix = 0, n;
      int         quoted = 0, kind;

      if(isspace((unsigned char)*p))          /* copy blanks verbatim */
      {
         while(isspace((unsigned char)*p)) p++;
         if(sb_add(&b, start, (size_t)(p - start))) goto NOMEM;
         continue;
      }
      /* Redirection prefix: <, >, >> */
      if(*p == '<' || *p == '>')
      {
         prefix = (p[0] == '>' && p[1] == '>') ? 2 : 1;
         p += prefix;
      }
      word = p;
      if(*p == '"')
      {
         quoted = 1;
         word = ++p;
         while(*p && *p != '"') p++;
         n = (size_t)(p - word);
         if(*p == '"') p++;
      }
      else
      {
         while(*p && !isspace((unsigned char)*p)) p++;
         n = (size_t)(p - word);
      }

      if(n < sizeof(tok))
      {
         memcpy(tok, word, n); tok[n] = '\0';
      }
      else tok[0] = '\0';

      if(tok[0] && looks_amiga(tok) &&
         (kind = shim_dos_hostpath(tok, host, sizeof(host),
                                   prefix && start[0] == '>')) >= 0 &&
         kind != SHIM_PATH_PLT)          /* PLT: only through Open() */
      {
         if(kind == SHIM_PATH_NIL)     strcpy(host, "/dev/null");
         if(kind == SHIM_PATH_CONSOLE) strcpy(host, "/dev/tty");
         if(sb_add(&b, start, prefix) || sb_add_quoted(&b, host))
            goto NOMEM;
      }
      else if(sb_add(&b, start, (size_t)(p - start)))   /* unchanged */
         goto NOMEM;
      (void)quoted;
   }
   return(b.s);

NOMEM:
   free(b.s);
   errno = ENOMEM;
   return(NULL);
}
