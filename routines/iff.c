/***************************************************************************

   Program:    
   File:       IFF.c
   
   Version:    V1.1
   Date:       25.02.91
   Function:   Interface routines for using PD IFF writing routines.
   
   Copyright:  SciTech Software 1991
   Author:     Andrew C. R. Martin
   Address:    SciTech Software
               23, Stag Leys,
               Ashtead,
               Surrey,
               KT21 2TD.
   Phone:      +44 (0372) 275775
   EMail:      UUCP: cbmuk!cbmuka!scitec!amartin
               JANET: andrew@uk.ac.ox.biop
               
****************************************************************************

   This program is not in the public domain, but it may be freely copied
   and distributed for no charge providing this header is included.
   The code may be modified as required, but any modifications must be
   documented so that the person responsible can be identified. If someone
   else breaks this code, I don't want to be blamed for code that does not
   work! The code may not be sold commercially without prior permission from
   the author, although it may be given away free with commercial products,
   providing it is made clear that this program is free and that the source
   code is provided with the program.

****************************************************************************

   Description:
   ============
   Provides a simple routine for writing a screen as an IFF file.
   Calls PD routines by:
      C. Scheppner            of CBM
      J.Morrison and S.Shaw   of Electronic Arts

****************************************************************************

   Usage:
   ======
   Must be linked with AmiHelp.lib (text.c) for ReqMessage();
   
   WriteIFF(wind,frontScreen,filename,flag)
   Input:   struct Window  *wind             Window in which to display
                                             message.
            struct Screen  *frontScreen      Screen to be saved
            char           *filename         Filename to save.
            int            flag              If set, a message will be
                                             displayed if the save is OK.

****************************************************************************

   Revision History:
   =================
   V1.1     08.12.92
   ANSId and added prototypes
   11.12.26 Function definitions in ANSI style: return types given (int
            where there was none), parameters declared in the list

***************************************************************************/

/***** System includes *****/
#include <exec/types.h>
#include <graphics/gfx.h>
#include <graphics/view.h>
#include <intuition/intuition.h>

/***** Includes for the E.A. IFF routines *****/
#include <iff/ilbm.h>
#include "mylib:AmigaSupp.h"  /* ReqMessage() etc. (10.12.26) */

/***** Structures and macros *****/
typedef struct
{
   ULONG ViewModes;
} CamgChunk;

#define PutCAMG(context, camg)  \
    PutCk(context, ID_CAMG, sizeof(CamgChunk),(BYTE *)camg)

#define bufSize 512

/***** For masking unwanted Viewmodes bits *****/
#define BADFLAGS  (SPRITES|VP_HIDE|GENLOCK_AUDIO|GENLOCK_VIDEO)
#define FLAGMASK  (~BADFLAGS)
#define CAMGMASK  (FLAGMASK & 0x0000FFFFL)


/* Prototypes
*/
int WriteIFF(struct Window  *wind,
             struct Screen  *frontScreen,
             char           *filename,
             int            flag);
IFFP PutPicture(LONG file,
               struct BitMap *bitmap,
               WORD *colorMap, 
               ULONG viewmodes);
IFFP PutAnILBM(LONG file,
               struct BitMap *bitmap,
               BYTE *mask,
               WORD *colorMap,
               UBYTE depth,
               ULONG viewmodes,
               Point2D *xy,
               BYTE *buffer,  
               LONG bufsize);


/**************************************************************************/
int WriteIFF(struct Window  *wind,
             struct Screen  *frontScreen,
             char           *filename,
             int            flag)
{
   int n=0;
   struct ViewPort *picViewPort;
   struct BitMap   *picBitMap;
   WORD            *picColorTable;
   ULONG            picViewModes;
   LONG            file;
   IFFP            iffp = NO_FILE;

   {
      if (!(file = Open(filename, MODE_NEWFILE)))
      {
         if(wind)ReqMessage(wind,"Can't open IFF file.",0);
         return(0);
      }
      else
      {
         Write(file,"x",1);  /* 1.1 so Seek to beginning works ? */

         picViewPort = &( frontScreen->ViewPort );
         picBitMap = (struct BitMap*)picViewPort->RasInfo->BitMap;
         picColorTable = (WORD *)picViewPort->ColorMap->ColorTable;
         picViewModes = (ULONG)picViewPort->Modes;

         iffp = PutPicture(file, picBitMap, picColorTable, picViewModes);
         Close(file);

         if (iffp == IFF_OKAY)
         {
            if(wind && flag)ReqMessage(wind,"Screen saved.",0);
            n=1;
         }
         else
         {
            if(wind)ReqMessage(wind,"Screen save failed.",0);
            n=0;
         }
      }
   }
   return(n);
}

/** PutPicture() ***********************************************************
 *
 * Put a picture into an IFF file.
 * This procedure calls PutAnILBM, passing in an <x, y> location of <0, 0>,
 * a NULL mask, and a locally-allocated buffer. It also assumes you want to
 * write out all the bitplanes in the BitMap.
 *
 ***************************************************************************/
Point2D nullPoint = {0, 0};

IFFP PutPicture(LONG file,
               struct BitMap *bitmap,
               WORD *colorMap, 
               ULONG viewmodes)
   {
   BYTE buffer[bufSize];
   return( PutAnILBM(file, bitmap, NULL,
           colorMap, bitmap->Depth, viewmodes,
           &nullPoint, buffer, bufSize) );
   }    

   
/** PutAnILBM() ************************************************************
 *
 * Write an entire BitMap as a FORM ILBM in an IFF file.
 * This version works for any display mode (C. Scheppner).
 *
 * Normal return result is IFF_OKAY.
 *
 * The utility program IFFCheck would print the following outline of the
 * resulting file:
 *
 *   FORM ILBM
 *     BMHD
 *     CAMG
 *     CMAP
 *     BODY       (compressed)
 *
 ***************************************************************************/
#define CkErr(expression)  {if (ifferr == IFF_OKAY) ifferr = (expression);}

IFFP PutAnILBM(LONG file,
               struct BitMap *bitmap,
               BYTE *mask,
               WORD *colorMap,
               UBYTE depth,
               ULONG viewmodes,
               Point2D *xy,
               BYTE *buffer,  
               LONG bufsize)
   {
   BitMapHeader bmHdr;
   CamgChunk    camgChunk;
   GroupContext fileContext, formContext;
   IFFP ifferr;
   WORD pageWidth, pageHeight;

   pageWidth  = (bitmap->BytesPerRow) << 3;
   pageHeight = bitmap->Rows;

   ifferr = InitBMHdr(&bmHdr, bitmap, mskNone,
                      cmpByteRun1, 0, pageWidth, pageHeight);
   /* You could write an uncompressed image by passing cmpNone instead
    * of cmpByteRun1 to InitBMHdr. */
   bmHdr.nPlanes = depth;   /* This must be  <= bitmap->Depth */
   if (mask != NULL) bmHdr.masking = mskHasMask;
   bmHdr.x = xy->x;   bmHdr.y = xy->y;

   camgChunk.ViewModes = viewmodes & CAMGMASK; /* Mask out unwanted bits! */

   CkErr( OpenWIFF(file, &fileContext, szNotYetKnown) );
   CkErr(StartWGroup(&fileContext, FORM, szNotYetKnown, ID_ILBM, &formContext));

   CkErr( PutBMHD(&formContext, &bmHdr) );
   CkErr( PutCAMG(&formContext, &camgChunk) );
   CkErr( PutCMAP(&formContext, colorMap, depth) );
   CkErr( PutBODY(&formContext, bitmap, mask, &bmHdr, buffer, bufsize) );

   CkErr( EndWGroup(&formContext) );
   CkErr( CloseWGroup(&fileContext) );
   return( ifferr );
   }
   
