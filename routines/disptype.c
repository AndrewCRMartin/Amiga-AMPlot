/***************************************************************************

   Program:    
   File:       disptype.c
   
   Version:    V1.1
   Date:       06.02.91
   Function:   Get display type
   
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
   Routine to find what type of machine one has---PAL or NTSC and whether
   the display is genlocked.

****************************************************************************

   Usage:
   ======
   disptype(GfxBase,pal,GenLock)
   Input:   GfxBase  *gbase   Pointer to structure of type GfxBase from opening
                              the graphics library.
   Output:  USHORT   *pal     1 if display is PAL, 0 if NTSC
            USHORT   *GenLock 1 if display is genlocked, 0 otherwise

****************************************************************************

   Revision History:
   =================
   V1.1  28.05.92    ANSIed
   11.12.26 Function definitions in ANSI style: return types given (int
            where there was none), parameters declared in the list

***************************************************************************/

// #include <exec/exec.h>
// #include <intuition/intuitionbase.h>
#include <graphics/gfxbase.h>

int disptype(struct GfxBase *gbase,
             USHORT         *pal,
             USHORT         *GenLock)
{
   *pal     = 0;
   *GenLock = 0;
   
   if((gbase->DisplayFlags) & PAL)    *pal     = 1;
   if((gbase->DisplayFlags) & NTSC)   *pal     = 0;
   if((gbase->DisplayFlags) & GENLOC) *GenLock = 1;

   return(0);
}
