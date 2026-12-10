/* icon.library (tool types) and the Workbench startup message.
 *
 * Programs on Linux are always started from a shell, so there is no
 * Workbench startup message: WBenchMsg, which SAS/C's startup code sets
 * for a program started from Workbench, is NULL, as it is for one
 * started from the CLI. There are no .info files either, so
 * GetDiskObject() finds no icon and returns NULL (IoErr()
 * ERROR_OBJECT_NOT_FOUND); callers then keep their defaults.
 *
 * FindToolType() and MatchToolValue() work on any tool type array, as
 * on the Amiga: names match case-insensitively, values are '|'-separated
 * alternatives. */
#include <strings.h>
#include <string.h>
#include <proto/dos.h>
#include <proto/icon.h>
#include <workbench/startup.h>

struct WBStartup *WBenchMsg = NULL;

struct DiskObject *GetDiskObject(STRPTR name)
{
   (void)name;
   SetIoErr(ERROR_OBJECT_NOT_FOUND);
   return(NULL);
}

void FreeDiskObject(struct DiskObject *diskobj)
{
   (void)diskobj;            /* GetDiskObject() never returns one */
}

/* "NAME" or "NAME=value": the value ("" for a bare NAME), or NULL. */
STRPTR FindToolType(STRPTR *toolTypeArray, STRPTR typeName)
{
   size_t n;

   if(!toolTypeArray || !typeName) return(NULL);
   n = strlen((const char *)typeName);
   for(; *toolTypeArray; toolTypeArray++)
   {
      const char *t = (const char *)*toolTypeArray;
      if(strncasecmp(t, (const char *)typeName, n)) continue;
      if(t[n] == '=') return((STRPTR)(t + n + 1));
      if(t[n] == '\0') return((STRPTR)(t + n));
   }
   return(NULL);
}

/* TRUE if value is one of the '|'-separated alternatives in typeString */
BOOL MatchToolValue(STRPTR typeString, STRPTR value)
{
   const char *p, *bar;
   size_t n;

   if(!typeString || !value) return(FALSE);
   n = strlen((const char *)value);
   for(p = (const char *)typeString; ; p = bar + 1)
   {
      bar = strchr(p, '|');
      if((size_t)((bar ? bar : p + strlen(p)) - p) == n &&
         !strncasecmp(p, (const char *)value, n))
         return(TRUE);
      if(!bar) return(FALSE);
   }
}
