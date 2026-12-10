/* Shim <clib/icon_protos.h>: icon.library, tool types only. */
#ifndef CLIB_ICON_PROTOS_H
#define CLIB_ICON_PROTOS_H
#include <workbench/workbench.h>

struct DiskObject *GetDiskObject(STRPTR name);
void   FreeDiskObject(struct DiskObject *diskobj);
STRPTR FindToolType(STRPTR *toolTypeArray, STRPTR typeName);
BOOL   MatchToolValue(STRPTR typeString, STRPTR value);
#endif
