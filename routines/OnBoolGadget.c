

//            UNTESTED!!!


/***************************************************************************

   Program:    
   File:       OnBoolGadget.c
   
   Version:    V1.0
   Date:       05.06.92
   Function:   Used to OnGadget() a bool gadget disabled with OffGadget()
   
   Copyright:  SciTech Software 1992
   Author:     Dr. Andrew C. R. Martin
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
   OffGadget() adds a `haze' over a boolean gadget, but OnGadget() does not
   clear this. The function replaces OnGadget() to clear the haze properly.

****************************************************************************

   Usage:
   ======
   Exactly as OnGadget().

****************************************************************************

   Revision History:
   =================
   11.12.26 Function definitions in ANSI style: return types given (int
            where there was none), parameters declared in the list

***************************************************************************/
#include <exec/types.h>
#include <intuition/intuition.h>
#include <proto/intuition.h>
#include <proto/graphics.h>

int OnBoolGadget(struct Gadget    *gadg,
                 struct Window    *wind,
                 struct Requester *req)
{
   int pos;
   
   if(req == NULL)
      pos = RemoveGList(wind, gadg, 1);
   else
      pos = RemoveGList((struct Window *)req,  gadg, 1);
   
   gadg->Flags &= ~GFLG_DISABLED;
   
   if(req == NULL)
      RectFill(req->RWindow->RPort,  gadg->LeftEdge,
                                     gadg->TopEdge,
                                     gadg->LeftEdge + gadg->Width,
                                     gadg->TopEdge  + gadg->Height);
   else
      RectFill(wind->RPort,          req->LeftEdge + gadg->LeftEdge,
                                     req->TopEdge  + gadg->TopEdge,
                                     req->LeftEdge + gadg->LeftEdge + gadg->Width,
                                     req->TopEdge  + gadg->TopEdge  + gadg->Height);
   AddGList(wind,gadg,pos,1,req);
   RefreshGList(gadg,wind,req,1);
   
   return(0);
}
