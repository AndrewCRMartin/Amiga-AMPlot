/* SAS/C library extras: see the shim <dos.h>. */
#include <errno.h>
#include <unistd.h>
#include <dos.h>

/* getcd(): the current directory. MoG's smallest buffer for it is
 * SMALLBUFF (101) bytes; a longer path is returned as "" (which also
 * means the current directory to AmigaDOS and to the shim), so the
 * caller's buffer is never overrun. Returns 0. */
#define SASC_GETCD_MAX 100

int getcd(int drive, char *path)
{
   char cwd[4096];
   (void)drive;
   if(!path) return(-1);
   if(getcwd(cwd, sizeof(cwd)) && strlen(cwd) <= SASC_GETCD_MAX)
      strcpy(path, cwd);
   else
      path[0] = '\0';
   return(0);
}
