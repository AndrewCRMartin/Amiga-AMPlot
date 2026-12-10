/* Shim <iff/packer.h>: EA's ByteRun1 packer interface (public domain,
 * 11/85), for routines/ILBM/packer.c and ilbmw.c. */
#ifndef PACKER_H
#define PACKER_H
#include <exec/types.h>

/* Worst-case packed size of a row of rowSize bytes. */
#define MaxPackedSize(rowSize)  ( (rowSize) + ( ((rowSize)+127) >> 7 ) )

/* Packs one row, advancing *pSource and *pDest; returns the packed size.
 * Declared without a prototype to match the K&R definition. */
extern LONG PackRow();
#endif /* PACKER_H */
