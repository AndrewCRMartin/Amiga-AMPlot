/* ARexx ports between processes, as Unix sockets: see shim_rexxsock.h.
 * Shared by the shim and the rx command: plain C and POSIX only. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <errno.h>
#include <unistd.h>
#include <dirent.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/socket.h>
#include <sys/un.h>
#include "shim_rexxsock.h"

/* ------------------------------------------------------------------ */
/* Names                                                               */
/* ------------------------------------------------------------------ */
/* The directory of ports; with create, made if need be. 0 if it is
 * usable: a directory of this user's that no one else can use. */
static int port_dir(char *buf, size_t size, int create)
{
   const char *env = getenv("AMIGA_REXX_DIR");
   struct stat st;
   int n;

   if(env && *env)
      n = snprintf(buf, size, "%s", env);
   else if((env = getenv("XDG_RUNTIME_DIR")) != NULL && *env)
      n = snprintf(buf, size, "%s/amiga-rexx", env);
   else
      n = snprintf(buf, size, "/tmp/amiga-rexx-%lu",
                   (unsigned long)getuid());
   if(n < 0 || (size_t)n >= size) return(-1);
   if(create && mkdir(buf, 0700) != 0 && errno != EEXIST) return(-1);
   if(lstat(buf, &st) != 0 || !S_ISDIR(st.st_mode) ||
      st.st_uid != getuid() || (st.st_mode & 077))
      return(-1);
   return(0);
}

/* The socket address of the port called name; 0 if it has one */
static int port_addr(const char *name, struct sockaddr_un *addr,
                     int create)
{
   char dir[sizeof(addr->sun_path)];
   int  n;

   if(!name || !*name || strchr(name, '/') || !strcmp(name, ".") ||
      !strcmp(name, ".."))
      return(-1);
   if(port_dir(dir, sizeof(dir), create) != 0) return(-1);
   memset(addr, 0, sizeof(*addr));
   addr->sun_family = AF_UNIX;
   n = snprintf(addr->sun_path, sizeof(addr->sun_path), "%s/%s", dir,
                name);
   return((n < 0 || (size_t)n >= sizeof(addr->sun_path)) ? -1 : 0);
}

/* Connect to the socket for name exactly; a stale one is removed */
static int connect_exact(const char *name)
{
   struct sockaddr_un addr;
   int fd;

   if(port_addr(name, &addr, 0) != 0) return(-1);
   if((fd = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0)) < 0)
      return(-1);
   if(connect(fd, (struct sockaddr *)&addr, sizeof(addr)) == 0)
      return(fd);
   if(errno == ECONNREFUSED) unlink(addr.sun_path);  /* its owner has gone */
   close(fd);
   return(-1);
}

int rexxsock_connect(const char *name, int nocase)
{
   char           dir[108];
   DIR           *d;
   struct dirent *e;
   int            fd = connect_exact(name);

   if(fd >= 0 || !nocase) return(fd);
   if(port_dir(dir, sizeof(dir), 0) != 0 || !(d = opendir(dir)))
      return(-1);
   while((e = readdir(d)) != NULL)
      if(strcmp(e->d_name, name) && !strcasecmp(e->d_name, name) &&
         (fd = connect_exact(e->d_name)) >= 0)
         break;
   closedir(d);
   return(fd);
}

int rexxsock_exists(const char *name)
{
   int fd = connect_exact(name);
   if(fd < 0) return(0);
   close(fd);
   return(1);
}

int rexxsock_listen(const char *name, unsigned long *id)
{
   struct sockaddr_un addr;
   struct stat st;
   int fd;

   if(port_addr(name, &addr, 1) != 0) return(-1);
   if(rexxsock_exists(name))                 /* another process's port */
      return(-1);
   unlink(addr.sun_path);                    /* stale */
   if((fd = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0)) < 0)
      return(-1);
   if(bind(fd, (struct sockaddr *)&addr, sizeof(addr)) != 0 ||
      listen(fd, 8) != 0)
   {
      close(fd);
      return(-1);
   }
   /* The name's inode (the socket's own, from fstat(), is another) */
   *id = (stat(addr.sun_path, &st) == 0) ? (unsigned long)st.st_ino : 0;
   return(fd);
}

void rexxsock_unlink(const char *name, unsigned long id)
{
   struct sockaddr_un addr;
   struct stat st;

   /* Only if the name is still this socket's */
   if(port_addr(name, &addr, 0) == 0 && stat(addr.sun_path, &st) == 0 &&
      (unsigned long)st.st_ino == id)
      unlink(addr.sun_path);
}

void rexxsock_unlisten(int fd, const char *name, unsigned long id)
{
   rexxsock_unlink(name, id);
   shutdown(fd, SHUT_RDWR);                  /* wakes a blocked accept() */
   close(fd);
}

/* ------------------------------------------------------------------ */
/* The protocol                                                        */
/* ------------------------------------------------------------------ */
static int send_all(int fd, const void *buf, size_t len)
{
   const char *p = buf;
   while(len)
   {
      ssize_t n = send(fd, p, len, MSG_NOSIGNAL);
      if(n < 0 && errno == EINTR) continue;
      if(n <= 0) return(-1);
      p   += n;
      len -= (size_t)n;
   }
   return(0);
}

static int recv_all(int fd, void *buf, size_t len)
{
   char *p = buf;
   while(len)
   {
      ssize_t n = recv(fd, p, len, 0);
      if(n < 0 && errno == EINTR) continue;
      if(n <= 0) return(-1);
      p   += n;
      len -= (size_t)n;
   }
   return(0);
}

/* A header line, without its newline */
static int recv_line(int fd, char *buf, size_t size)
{
   size_t i = 0;
   char   c;

   for(;;)
   {
      if(recv_all(fd, &c, 1) != 0) return(-1);
      if(c == '\n') break;
      if(i + 1 >= size) return(-1);
      buf[i++] = c;
   }
   buf[i] = '\0';
   return(0);
}

/* n bytes, as a malloc()ed C string */
static char *recv_string(int fd, long n)
{
   char *s;
   if(n < 0 || n > 16L * 1024 * 1024 || !(s = malloc((size_t)n + 1)))
      return(NULL);
   if(recv_all(fd, s, (size_t)n) != 0) { free(s); return(NULL); }
   s[n] = '\0';
   return(s);
}

static int send_header(int fd, const char *fmt, long a, long b, int two)
{
   char buf[64];
   int  n = two ? snprintf(buf, sizeof(buf), fmt, a, b)
                : snprintf(buf, sizeof(buf), fmt, a);
   return(send_all(fd, buf, (size_t)n));
}

int rexxsock_command(int fd, const char *command, long *rc,
                     char **result, rexxsock_setvar_fn *setvar,
                     void *ctx)
{
   char  line[64];
   long  a, b;

   *rc     = 0;
   *result = NULL;
   if(send_header(fd, "C %ld\n", (long)strlen(command), 0, 0) != 0 ||
      send_all(fd, command, strlen(command)) != 0)
      return(-1);
   for(;;)
   {
      if(recv_line(fd, line, sizeof(line)) != 0) return(-1);
      if(sscanf(line, "V %ld %ld", &a, &b) == 2)
      {
         char *name = recv_string(fd, a), *value;
         if(!name) return(-1);
         if(!(value = recv_string(fd, b))) { free(name); return(-1); }
         if(setvar) setvar(ctx, name, value, b);
         free(name);
         free(value);
      }
      else if(sscanf(line, "R %ld %ld", &a, &b) == 2)
      {
         *rc = a;
         if(b >= 0 && !(*result = recv_string(fd, b))) return(-1);
         return(0);
      }
      else
         return(-1);
   }
}

int rexxsock_read_command(int fd, char **command)
{
   char line[64];
   long n;

   *command = NULL;
   if(recv_line(fd, line, sizeof(line)) != 0 ||
      sscanf(line, "C %ld", &n) != 1 ||
      !(*command = recv_string(fd, n)))
      return(-1);
   return(0);
}

int rexxsock_send_var(int fd, const char *name, const char *value,
                      long length)
{
   if(send_header(fd, "V %ld %ld\n", (long)strlen(name), length, 1) != 0 ||
      send_all(fd, name, strlen(name)) != 0 ||
      send_all(fd, value, (size_t)length) != 0)
      return(-1);
   return(0);
}

int rexxsock_send_result(int fd, long rc, const char *result)
{
   if(send_header(fd, "R %ld %ld\n", rc,
                  result ? (long)strlen(result) : -1L, 1) != 0)
      return(-1);
   return(result ? send_all(fd, result, strlen(result)) : 0);
}
