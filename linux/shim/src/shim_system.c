/* system() for the original sources, as SAS/C provided it: the command
 * line is an AmigaDOS one ("mog:cpk >nil: file"). Linked with
 * -Wl,--wrap=system (see linux/CMakeLists.txt), so every call to
 * system() in the original code arrives here; the device and assign
 * names are translated (shim_dos_hostcommand) and the result is run by
 * glibc's system() (/bin/sh).
 *
 * Return value: the command's exit code, as SAS/C returned the
 * command's return code; -1 if it could not be run or was killed. */
#include <errno.h>
#include <sys/wait.h>
#include "shim_dos_internal.h"

int __real_system(const char *command);

int __wrap_system(const char *command)
{
   char *host;
   int   status;

   if(!command) return(__real_system(NULL));
   if(!(host = shim_dos_hostcommand(command))) return(-1);
   status = __real_system(host);
   free(host);
   if(status == -1 || !WIFEXITED(status)) return(-1);
   return(WEXITSTATUS(status));
}
