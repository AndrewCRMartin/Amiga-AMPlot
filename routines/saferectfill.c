/***************************************************************************

   Program:    
   File:       SafeRectFill.c 
   
   Version:    V1.2
   Date:       06.02.91
   Function:   Safe version of RectFill
   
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
   This routine calls RectFill having checked the coordinates are in the
   correct order. Also doesn't bother if the rectangle has zero size
   in either direction.

****************************************************************************

   Usage:
   ======
   SafeRectFill(rastport,x1,y1,x2,y2)
   Input:   struct RastPort   *rastport      A rastport into which to draw
            int               x1,y1,x2,y2    Coordinates

****************************************************************************

   Revision History:
   =================
   V1.1  28.05.92    ANSIed
   V1.2  09.06.92    Added max() and min() as macros
   11.12.26 Function definitions in ANSI style: return types given (int
            where there was none), parameters declared in the list

***************************************************************************/
/* Includes
*/
#include <exec/types.h>
#include <intuition/intuition.h>
#include <proto/graphics.h>

/**************************************************************************/
/* Macros
*/
#ifndef max
#define max(x, y) (((x) > (y)) ? (x) : (y))
#define min(x, y) (((x) < (y)) ? (x) : (y))
#endif

/**************************************************************************/
int SafeRectFill(struct RastPort *rastport,
                 int             x1,
                 int             y1,
                 int             x2,
                 int             y2)
{
   int BRx,BRy, /* Bottom right X & Y for RectFill */
       TLx,TLy; /* Top left     X & Y for RectFill */

   BRx = max(x1,x2);
   BRy = max(y2,y1);
   TLx = min(x1,x2);
   TLy = min(y2,y1);
   if((BRx-TLx != 0) && (TLy-BRy != 0))
      RectFill(rastport,TLx,TLy,BRx,BRy);

   return(0);
}
