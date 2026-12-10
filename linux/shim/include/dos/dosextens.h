/* Shim <dos/dosextens.h>.
 *
 * struct FileHandle is deliberately left INCOMPLETE. MoG stores the BPTR
 * returned by Open() in a `struct FileHandle *` and casts it back with
 * Close((BPTR)fh) without ever dereferencing it (see the audit, section 4).
 * In the shim that value is a small handle number (an index into the
 * shim's file table), so the type being incomplete makes the compiler
 * reject any accidental dereference.
 *
 * Small handle numbers are a deliberate 64-bit safety measure: all file
 * and lock BPTRs are below 0x7FFF (asserted in shim_dos.c), so they are
 * never truncated, even where the original code keeps them in a LONG or
 * int (routines/iff.c). */
#ifndef DOS_DOSEXTENS_H
#define DOS_DOSEXTENS_H
#include <dos/dos.h>

struct FileHandle;

/* The same holds for locks: Lock() returns a small handle number (from
 * 0x4000 up, distinct from file handles), which routines/GetAFile/
 * getfile.c keeps in a `struct FileLock *`. */
struct FileLock;
#endif /* DOS_DOSEXTENS_H */
