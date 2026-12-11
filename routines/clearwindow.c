/***************************************************************************

   Program:    
   File:       ClearWindow.c
   
   Version:    V1.1
   Date:       06.02.91
   Function:   Clear an Intuition window
   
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
   Clears an Intuition window using RectFill()

****************************************************************************

   Usage:
   ======
   ClearWindow(wind)
   Inputs:    Window  *wind     Pointer to a window structure

****************************************************************************

   Revision History:
   =================
   V1.1  28.05.92    ANSI'd
   11.12.26 Function definitions in ANSI style: return types given (int
            where there was none), parameters declared in the list

***************************************************************************/


#include <exec/types.h>
#include <intuition/intuition.h>

#include <proto/intuition.h>
#include <proto/graphics.h>

int ClearWindow(struct Window *wind)
{
   int top,left,right,bottom,pen;
   
   top    = wind->BorderTop;
   bottom = wind->Height - wind->BorderBottom;
   left   = wind->BorderLeft;
   right  = wind->Width  - wind->BorderRight;
   
   pen    = wind->RPort->FgPen;
   
   SetAPen(wind->RPort,0);
   RectFill(wind->RPort,left,top,right,bottom);
   SetAPen(wind->RPort,pen);

   return(0);
}
