/***************************************************************************

   Program:    
   File:       GadMenu.c
   
   Version:    V1.1
   Date:       06.02.91
   Function:   Gadget and Requester bits & pieces
   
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
   Routines to check & uncheck menu items and to select or unselect gadgets

****************************************************************************

   Usage:
   ======
   Check(item)
   Uncheck(item)
   
   Input:   struct menuItem   *item       A pointer to a menu item
   
   Puts or removes a check mark by a menu item.
   
   
   
   Select(item)
   Unselect(item)
   
   Input:   struct Gadget     *item       A pointer to a gadget
   
   Selects or unselects a gadget.

****************************************************************************

   Revision History:
   =================
   V1.1  28.05.92    ANSIed
   11.12.26 Function definitions in ANSI style: return types given (int
            where there was none), parameters declared in the list

***************************************************************************/
#include <exec/types.h>
#include <intuition/intuition.h>
#define UNCHECK (0xFFFF - CHECKED)
#define UNSELECT (0xFFFF - SELECTED)

/*------------------------------------------------------------------------*/
int Check(struct MenuItem *item)
{
   item->Flags |= CHECKED;
   return(0);
}

/*------------------------------------------------------------------------*/
int Uncheck(struct MenuItem *item)
{
   item->Flags &= UNCHECK;
   return(0);
}

/*------------------------------------------------------------------------*/
int Select(struct Gadget *item)
{
   item->Flags |= SELECTED;
   return(0);
}

/*------------------------------------------------------------------------*/
int Unselect(struct Gadget *item)
{
   item->Flags &= UNSELECT;
   return(0);
}

