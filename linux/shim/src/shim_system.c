/* system() for the original sources, as SAS/C provided it: the command
 * line is an AmigaDOS one ("mog:cpk >nil: file"). Linked with
 * -Wl,--wrap=system (see linux/CMakeLists.txt), so every call to
 * system() in the original code arrives here; the device and assign
 * names are translated (shim_dos_hostcommand) and the result is run by
 * glibc's system() (/bin/sh).
 *
 * ARexx's rxset command ("REXXC:rxset name value") is run here, on the
 * clip list of the shim's ARexx (shim_rexx.c), when that is built in:
 * the list is in this process, so a separate program could not reach
 * it.
 *
 * Return value: the command's exit code, as SAS/C returned the
 * command's return code; -1 if it could not be run or was killed. */
#include <errno.h>
#include <strings.h>
#include <sys/wait.h>
#include "shim_dos_internal.h"
#include "shim_rexx.h"

int __real_system(const char *command);

/* rxset name [value]: set the clip (remove it if there is no value).
 * Returns 1 if command was an rxset command, 0 if not. */
static int rxset(const char *command)
{
   const char *p = command, *word, *base, *name, *value;
   size_t      len, namelen;
   char       *key;

   while(*p == ' ' || *p == '\t') p++;
   word = p;
   len  = strcspn(p, " \t");
   for(base = word + len; base > word && base[-1] != ':' &&
                          base[-1] != '/'; base--) ;
   if((size_t)(word + len - base) != 5 || strncasecmp(base, "rxset", 5))
      return(0);
   p = word + len;
   while(*p == ' ' || *p == '\t') p++;
   name    = p;
   namelen = strcspn(p, " \t");
   if(!namelen) return(1);
   p = name + namelen;
   while(*p == ' ' || *p == '\t') p++;
   value = p;
   for(len = strlen(value); len && (value[len-1] == ' ' ||
                                    value[len-1] == '\t' ||
                                    value[len-1] == '\n'); len--) ;
   if(!(key = strndup(name, namelen))) return(1);
   if(len)
   {
      char *v = strndup(value, len);
      if(v) shim_rexx_setclip(key, v);
      free(v);
   }
   else
      shim_rexx_setclip(key, NULL);
   free(key);
   return(1);
}

int __wrap_system(const char *command)
{
   char *host;
   int   status;

   if(!command) return(__real_system(NULL));
   if(shim_rexx_available() && rxset(command)) return(0);
   if(!(host = shim_dos_hostcommand(command))) return(-1);
   status = __real_system(host);
   free(host);
   if(status == -1 || !WIFEXITED(status)) return(-1);
   return(WEXITSTATUS(status));
}
