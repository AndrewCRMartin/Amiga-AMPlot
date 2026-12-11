/***************************************************************************

   Program:    
   File:       Make3D.c
   
   Version:    V1.0
   Date:       01/11/91
   Function:   Walk a gadget linked list giving them all 3D style borders
   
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
   This routine draws 3D style borders around all the gadgets in a linked
   list from a Window or a Requester.

****************************************************************************

   Usage:
   ======
   Make3D(parent, requester, usepens, tlpen, brpen)
   Input:   APTR     parent      Pointer to the parent Window or Requester
            int      requester   Flag to indicate this is a Requester
            int      usepens     Flag to indicate pens will be specified
            int      tlpen       Top left pen number
            int      brpen       Bottom right pen number

****************************************************************************

   Revision History:
   =================
   11.12.26 Function definitions in ANSI style: return types given (int
            where there was none), parameters declared in the list

***************************************************************************/
#include <exec/types.h>
#include <intuition/intuition.h>

#include "MyLib:AmigaSupp.h"

/**************************************************************************/
int Make3D(APTR parent,
           int  requester,
           int  usepens,
           int  tlpen,
           int  brpen)
{
   struct Gadget *g;
   
   /* Put a Window and a Requester structure in the same bit of memory */
   union WinReq
   {
      struct Window    *wind;
      struct Requester *req;
   }  par;
   
   /* Make this union point to the input parent structure */
   par.wind    = (struct Window *)parent;
   par.req     = (struct Requester *)parent;
   
   /* If it's a Requester, walk the requester gadget list */
   if(requester)
   {
      for(g=par.req->ReqGadget; g; g=g->NextGadget)
      {
         /* If it's not an image type gadget */
         if(!(g->Flags & GADGIMAGE))
         {
            /* Kill the current border, so RefreshGadgets won't ruin out
               pretty 3D border.
            */
            g->GadgetRender = NULL;
            
            /* If we've specified pens, use the pens */
            if(usepens)
            {
               if(g->GadgetType & STRGADGET)
               {
                  DBorder3D(par.req->ReqLayer->rp,g->LeftEdge,
                                                  g->TopEdge,
                                                  g->Width,
                                                  g->Height,
                                                  tlpen,
                                                  brpen);
               }
               else
               {
                  Border3D(par.req->ReqLayer->rp,g->LeftEdge,
                                                 g->TopEdge,
                                                 g->Width,
                                                 g->Height,
                                                 tlpen,
                                                 brpen);
               }
            }
            else  /* Use automatic pens */
            {
               if(g->GadgetType & STRGADGET)
               {
                  WBDBorder(par.req->ReqLayer->rp,g->LeftEdge,
                                                  g->TopEdge,
                                                  g->Width,
                                                  g->Height);
               }
               else
               {
                  WBBorder(par.req->ReqLayer->rp,g->LeftEdge,
                                                 g->TopEdge,
                                                 g->Width,
                                                 g->Height);
               }
            }
         }
      }
   }
   else  /* If it's a Window, walk the window gadget list */
   {
      for(g=par.wind->FirstGadget; g; g=g->NextGadget)
      {
         /* If this isn't a system gadget and it's not an image type gadget */
         if(!(g->GadgetType & SYSGADGET) && !(g->Flags & GADGIMAGE))
         {
            /* Kill the current border, so RefreshGadgets won't ruin out
               pretty 3D border.
            */
            g->GadgetRender = NULL;
            
            /* If we've specified pens, use the pens */
            if(usepens)
            {
               if(g->GadgetType == STRGADGET)
               {
                  DBorder3D(par.wind->RPort,g->LeftEdge,
                                            g->TopEdge,
                                            g->Width,
                                            g->Height,
                                            tlpen,
                                            brpen);
               }
               else
               {
                  Border3D(par.wind->RPort,g->LeftEdge,
                                           g->TopEdge,
                                           g->Width,
                                           g->Height,
                                           tlpen,
                                           brpen);
               }
            }
            else  /* Use automatic pens */
            {
               if(g->GadgetType == STRGADGET)
               {
                  WBDBorder(par.wind->RPort,g->LeftEdge,
                                            g->TopEdge,
                                            g->Width,
                                            g->Height);
               }
               else
               {
                  WBBorder(par.wind->RPort,g->LeftEdge,
                                           g->TopEdge,
                                           g->Width,
                                           g->Height);
               }
            }
         }
      }
   }
   return(0);
}
