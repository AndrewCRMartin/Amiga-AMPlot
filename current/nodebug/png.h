/***************************************************************************

   Program:    AMPlot2
   File:       png.h

   Version:    V1.0
   Date:       11.12.26
   Function:   Include file for the PNG (Portable Network Graphics) writer

   Copyright:  SciTech Software 1992
   Author:     Dr. Andrew C. R. Martin

****************************************************************************

   Revision History:
   =================
   11.12.26 Original

***************************************************************************/
#ifndef _PNG_H
#define _PNG_H

#include <exec/types.h>
#include <dos/dosextens.h>
#include <graphics/gfx.h>

/* Return values of PNGWriteBitMap()                                       */
#define PNG_OK        0
#define PNG_NOMEM     1
#define PNG_WRITEERR  2

/* Prototypes for functions defined in png.c */
int PNGContentBounds(struct BitMap *bm,
                     int           width,
                     int           height,
                     int           background,
                     int           *xmin,
                     int           *ymin,
                     int           *xmax,
                     int           *ymax);
int PNGWriteBitMap(struct FileHandle *fh,
                   struct BitMap     *bm,
                   int               x0,
                   int               y0,
                   int               width,
                   int               height,
                   UBYTE             *rgb,
                   int               ncolours,
                   int               dpi);

#endif
