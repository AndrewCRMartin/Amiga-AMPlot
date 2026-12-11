/***************************************************************************

   Program:    
   File:       HandleMenu.c
   
   Version:    V1.0
   Date:       06.02.91
   Function:   Handle multi-select menus
   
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
   This routine handles chains of menu codes from multiselection, getting the
   Menu Item address for each and passing it to a routine called HandleEvent()
   which does the work of processing menu events.

****************************************************************************

   Usage:
   ======
   HandleMenu(firstcode,Menu1)
   Input:   USHORT      firstcode   Menu code from IntuiMessage
            struct Menu *Menu1      Pointer to first menu in the list

****************************************************************************

   Revision History:
   =================
   11.12.26 Function definitions in ANSI style: return types given (int
            where there was none), parameters declared in the list

***************************************************************************/
#include <exec/types.h>
#include <intuition/intuition.h>
#include <proto/intuition.h>

/**************************************************************************/
/* Prototypes
*/
int HandleEvent(APTR item);

/**************************************************************************/
int HandleMenu(USHORT firstcode, struct Menu *Menu1)
{
   struct MenuItem *item;
   USHORT nextcode = firstcode;
   while(nextcode != MENUNULL)
   {
      item = (struct MenuItem *)ItemAddress(Menu1, (long)nextcode);
      HandleEvent((APTR)item);
      nextcode = item->NextSelect;
   }
   return(0);
}
