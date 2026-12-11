/* rx: run an ARexx program from a shell, as the Amiga's rx command did,
 * on Regina REXX. Its commands to the public port of a running program
 * on the shim (ADDRESS "AMPlot.1") are sent to that program, and RC,
 * RESULT and the variables the program sets come back, as with ARexx
 * (the ports are Unix sockets: shim/src/shim_rexxsock.h).
 *
 *    rx program [argument string]
 *    rx 'address "AMPlot.1" endmacro'
 *
 * The program is looked for as named, then with ".rexx" added, then in
 * REXX: (AMIGA_ASSIGN_REXX, a list of directories separated by colons,
 * else $AMIGA_ROOT/REXX, else ~/.config/amiga/REXX); "REXX:name" looks
 * only there. If no file is found and a single argument was given that
 * is not just a name (it has spaces, quotes, ';', '=' or '('), it is
 * the program itself (an ARexx "string file").
 *
 * The initial ADDRESS is COMMAND (the shell). The exit status is the
 * program's return code (as an exit status, so 0-255); 5 if the program
 * was not found, 10 for a Rexx error (Regina reports it on stderr).
 * GETCLIP() and SETCLIP() work on a clip list of rx's own: the clip
 * list of a program on the shim is its own.
 *
 * Shares shim_regina.c, which runs the program, with the shim. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <unistd.h>
#include <sys/stat.h>
#include "shim_rexx.h"
#include "shim_rexxsock.h"

/* ------------------------------------------------------------------ */
/* For shim_regina.c                                                   */
/* ------------------------------------------------------------------ */
/* Connections to ports, kept for the life of the program */
struct Conn {
   struct Conn *next;
   char        *name;
   int          fd;
};
static struct Conn *conns = NULL;

static struct Conn *find_conn(const char *env)
{
   struct Conn *c;
   int          fd;

   for(c = conns; c; c = c->next)
      if(!strcasecmp(c->name, env)) return(c);
   if((fd = rexxsock_connect(env, 1)) < 0) return(NULL);
   if(!(c = calloc(1, sizeof(*c))) || !(c->name = strdup(env)))
   {
      free(c);
      close(fd);
      return(NULL);
   }
   c->fd = fd;
   c->next = conns;
   conns = c;
   return(c);
}

static void drop_conn(struct Conn *gone)
{
   struct Conn **p;
   for(p = &conns; *p; p = &(*p)->next)
      if(*p == gone)
      {
         *p = gone->next;
         close(gone->fd);
         free(gone->name);
         free(gone);
         return;
      }
}

int shim_rexx_command(const char *env, const char *command,
                      long *rc, char **result,
                      shim_setvar_fn *setvar, void *ctx)
{
   struct Conn *c;
   int          tries;

   *rc     = 0;
   *result = NULL;
   for(tries = 0; tries < 2; tries++)       /* once more, if it had gone */
   {
      if(!(c = find_conn(env))) return(SHIM_RXC_NOHOST);
      if(rexxsock_command(c->fd, command, rc, result, setvar, ctx) == 0)
         return(SHIM_RXC_DONE);
      drop_conn(c);
   }
   *rc = 20;                                 /* RC_FATAL */
   return(SHIM_RXC_DONE);
}

/* The clip list: rx's own */
struct Clip {
   struct Clip *next;
   char        *name, *value;
};
static struct Clip *clips = NULL;

char *shim_rexx_getclip(const char *name)
{
   struct Clip *c;
   for(c = clips; c; c = c->next)
      if(!strcmp(c->name, name)) return(strdup(c->value));
   return(NULL);
}

void shim_rexx_setclip(const char *name, const char *value)
{
   struct Clip **p, *c;

   for(p = &clips; *p; p = &(*p)->next)
      if(!strcmp((*p)->name, name)) break;
   if(*p)
   {
      c = *p;
      if(value)
      {
         char *v = strdup(value);
         if(v) { free(c->value); c->value = v; }
         return;
      }
      *p = c->next;
      free(c->name); free(c->value); free(c);
   }
   else if(value && (c = calloc(1, sizeof(*c))) != NULL)
   {
      c->name  = strdup(name);
      c->value = strdup(value);
      if(c->name && c->value) { c->next = clips; clips = c; }
      else { free(c->name); free(c->value); free(c); }
   }
}

/* ------------------------------------------------------------------ */
/* Finding the program                                                 */
/* ------------------------------------------------------------------ */
static int is_file(const char *path)
{
   struct stat st;
   return(stat(path, &st) == 0 && S_ISREG(st.st_mode));
}

/* name, or name.rexx, in dir (NULL: as it is); 1 if found */
static int try_dir(const char *dir, const char *name, char *path,
                   size_t size)
{
   const char *base = strrchr(name, '/');
   int         ext = !strchr(base ? base + 1 : name, '.');

   snprintf(path, size, "%s%s%s", dir ? dir : "", dir ? "/" : "", name);
   if(is_file(path)) return(1);
   if(ext)
   {
      snprintf(path, size, "%s%s%s.rexx", dir ? dir : "", dir ? "/" : "",
               name);
      if(is_file(path)) return(1);
   }
   return(0);
}

/* In REXX: */
static int try_rexx_dirs(const char *name, char *path, size_t size)
{
   const char *env = getenv("AMIGA_ASSIGN_REXX"), *home;
   char        dir[1024], *list, *d, *save;
   int         found = 0;

   if(env && *env)
   {
      if(!(list = strdup(env))) return(0);
      for(d = strtok_r(list, ":", &save); d && !found;
          d = strtok_r(NULL, ":", &save))
         found = try_dir(d, name, path, size);
      free(list);
      return(found);
   }
   if((env = getenv("AMIGA_ROOT")) != NULL && *env)
      snprintf(dir, sizeof(dir), "%s/REXX", env);
   else if((home = getenv("HOME")) != NULL)
      snprintf(dir, sizeof(dir), "%s/.config/amiga/REXX", home);
   else
      return(0);
   return(try_dir(dir, name, path, size));
}

static int find_program(const char *name, char *path, size_t size)
{
   if(!strncasecmp(name, "REXX:", 5))
      return(try_rexx_dirs(name + 5, path, size));
   if(try_dir(NULL, name, path, size)) return(1);
   return(!strchr(name, '/') && try_rexx_dirs(name, path, size));
}

/* ------------------------------------------------------------------ */
int main(int argc, char **argv)
{
   char        path[2048], *line, *result = NULL;
   const char *arg[1];
   size_t      len = 0;
   long        rc = 0;
   int         i, nargs = 0, err;

   if(argc < 2 || !strcmp(argv[1], "-h") || !strcmp(argv[1], "--help"))
   {
      fprintf(stderr,
              "Usage: rx program [argument string]\n"
              "       rx 'rexx statements'\n"
              "Runs an ARexx program on Regina REXX; ADDRESS can name "
              "the port of a\nrunning program, such as \"AMPlot.1\".\n");
      return(argc < 2 ? 5 : 0);
   }

   /* The rest of the command line: the program's argument string, or
      the program itself */
   for(i = 1; i < argc; i++) len += strlen(argv[i]) + 1;
   if(!(line = calloc(1, len + 1))) return(20);
   for(i = 1; i < argc; i++)
   {
      if(i > 1) strcat(line, " ");
      strcat(line, argv[i]);
   }

   if(find_program(argv[1], path, sizeof(path)))
   {
      char *rest = line + strlen(argv[1]);
      while(*rest == ' ') rest++;
      if(*rest) arg[nargs++] = rest;
      err = shim_regina_run(path, NULL, nargs, arg, 0, "COMMAND", &rc,
                            &result);
   }
   else if(argc == 2 && strpbrk(argv[1], " \t;'\"=("))
      err = shim_regina_run("rx", line, 0, arg, 0, "COMMAND", &rc,
                            &result);
   else
   {
      fprintf(stderr, "rx: program not found: %s\n", argv[1]);
      free(line);
      return(5);
   }

   free(line);
   free(result);
   if(err) return(10);
   return((int)(rc & 0xFF));
}
