/* Shim <workbench/workbench.h>: struct DiskObject, as far as programs
 * read it. current/main.c (ProcessToolTypes) reads do_ToolTypes. The
 * Workbench-private fields (gadget imagery, positions) are omitted:
 * nothing creates a DiskObject except the shim's GetDiskObject(). */
#ifndef WORKBENCH_WORKBENCH_H
#define WORKBENCH_WORKBENCH_H
#include <exec/types.h>

#define WBDISK      1
#define WBDRAWER    2
#define WBTOOL      3
#define WBPROJECT   4
#define WBGARBAGE   5
#define WBDEVICE    6
#define WBKICK      7
#define WBAPPICON   8

#define WB_DISKMAGIC    0xE310
#define WB_DISKVERSION  1

#define NO_ICON_POSITION (0x80000000L)

struct DiskObject {
   UWORD   do_Magic;          /* WB_DISKMAGIC                           */
   UWORD   do_Version;        /* WB_DISKVERSION                         */
   UBYTE   do_Type;           /* WBTOOL, WBPROJECT, ...                 */
   STRPTR  do_DefaultTool;
   STRPTR *do_ToolTypes;      /* NULL-terminated array of "NAME=value"  */
   LONG    do_CurrentX;
   LONG    do_CurrentY;
   LONG    do_StackSize;
};
#endif /* WORKBENCH_WORKBENCH_H */
