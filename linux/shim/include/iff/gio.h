/* Shim <iff/gio.h>: EA's "generic I/O" layer for IFF-85. As in the EA
 * header with GIO_ACTIVE 0 (no write buffering), every G call is the
 * plain AmigaDOS call, which the shim implements. */
#ifndef GIO_H
#define GIO_H
#include <exec/types.h>
#include <libraries/dos.h>
#include <proto/dos.h>

#define GIO_ACTIVE 0

#define GOpen(filename, openmode)        Open((filename), (openmode))
#define GClose(file)                     Close(file)
#define GRead(file, buffer, nBytes)      Read((file), (buffer), (nBytes))
#define GWrite(file, buffer, nBytes)     Write((file), (buffer), (nBytes))
#define GSeek(file, position, mode)      Seek((file), (position), (mode))
#define GWriteDeclare(file, buffer, nBytes)  (0)
#define GWriteFlush(file)                (0)
#define GWriteUndeclare(file)            (0)
#endif /* GIO_H */
