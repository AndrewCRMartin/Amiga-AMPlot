/* Shim for SAS/C <dos.h> (current/rou1.c:65), NOT the MS-DOS header.
 * SAS/C's version declares Amiga-flavoured C library extras. MoG uses
 * getcd(); stpcpy() comes from glibc <string.h>. */
#ifndef SHIM_SASC_DOS_H
#define SHIM_SASC_DOS_H
#include <proto/dos.h>

/* Copy the current directory into path (drive is ignored). 0 = success. */
int getcd(int drive, char *path);
#endif
