/* Shim <clib/dos_protos.h>: dos.library, NDK signatures.
 * Implemented in linux/shim/src/shim_dos.c on POSIX file descriptors;
 * AmigaDOS names are translated as described in shim_dospath.c. */
#ifndef CLIB_DOS_PROTOS_H
#define CLIB_DOS_PROTOS_H
#include <dos/dos.h>
#include <dos/dosextens.h>

BPTR Open(CONST_STRPTR name, LONG accessMode);
LONG Close(BPTR file);
LONG Read(BPTR file, APTR buffer, LONG length);
LONG Write(BPTR file, CONST_STRPTR buffer, LONG length);
/* Returns the previous position, or -1 on error. */
LONG Seek(BPTR file, LONG position, LONG offset);
BPTR Lock(CONST_STRPTR name, LONG type);
void UnLock(BPTR lock);
BPTR DupLock(BPTR lock);
LONG Examine(BPTR lock, struct FileInfoBlock *fileInfoBlock);
LONG ExNext(BPTR lock, struct FileInfoBlock *fileInfoBlock);
BPTR CurrentDir(BPTR lock);
BPTR Input(void);
BPTR Output(void);
LONG IsInteractive(BPTR file);
LONG IoErr(void);
LONG SetIoErr(LONG result);
LONG DeleteFile(CONST_STRPTR name);
LONG Rename(CONST_STRPTR oldName, CONST_STRPTR newName);
void Delay(LONG timeout);
LONG Execute(CONST_STRPTR string, BPTR input, BPTR output);
#endif
