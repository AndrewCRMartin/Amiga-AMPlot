/***************************************************************************

   Program:    STSLib
   File:       Cleanup.c
   
   Version:    V1.3
   Date:       10.12.26
   Function:   Routines to cleanup after use of STSLib
   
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

   This program is copyright. Any copying without the permission of
   SciTech Software is illegal.

   Executables resulting from compiling with this code are freely
   distributable providing SciTech Software is acknowledged. Please see
   the manual for full distribution and copyright details.

****************************************************************************

   Description:
   ============
   
   STSLib is a library of routines to build 3D-look gadgets, window-based
   requesters and menus which correct their size to match the current 
   screen font. Compatible with both AmigaDOS V1.3 and V2.0
   
>>>   NOTE:                                                              <<<
>>>   Assumes IntuitionBase has been opened and defined as an extern!    <<<

****************************************************************************

   Usage:
   ======

****************************************************************************

   Revision History:
   =================
   V1.2     14.05.92
   Modified release to include revisions V1.01-V1.08

   V1.3     10.12.26
   FreeSTSGadgets(): gadget types are numbers, not bits, so test for a
   proportional gadget by value: (type & GTYP_PROPGADGET) was also true
   for boolean gadgets (1 & 3), so a check box's static border was
   passed to free(). Non-STS gadgets are now stepped past (the loop
   never moved on from one) and the list of them is NULL-terminated.
   11.12.26 Function definitions in ANSI style: return types given (int
            where there was none), parameters declared in the list

***************************************************************************/
#include "sts_include.h"

/* The gadget type, without the GTYP_REQGADGET etc. bits (OS 2.0
   headers do not define this; later ones do, with this value)
*/
#ifndef GTYP_GTYPEMASK
#define GTYP_GTYPEMASK 0x0007
#endif

/**************************************************************************/
/*>struct Gadget *FreeSTSGadgets(struct Gadget *firstgadget)
   ---------------------------------------------------------
   Input:   struct Gadget *firstgadget    Start of gadget list
   Returns: struct Gadget *               Start of list of any non-STS
                                          gadgets, which haven't been freed.
   
   Frees memory allocated by BuildBoolGadget() or BuildStringGadget(). Note 
   that the gadget list must be detached from the Window before calling this
   routine. Alternatively, it should be called AFTER CloseWindow(). Checks
   the GadgetID field to check the STS_GADGET bit has been set. Any non-STS
   gadgets will be linked back into a list, the head of which will be 
   returned by the routine.
*/
struct Gadget *FreeSTSGadgets(struct Gadget *firstgadget)
{
   struct Gadget  *gadglist = NULL,    /* Used for return value           */
                  *gadg     = NULL,    /* Used to build return list       */
                  *gadg1,   *gadg2;    /* Used to step through list       */

   /* Step through gadget list */
   for(gadg1=firstgadget; gadg1 != NULL;)
   {
      /* If it's an STS gadget, free it */
      if(isSTS(gadg1))
      {
         /* Free gadget's borders or images. We only use an image structure
            with proportional gadgets, so we check for this.
            Also, don't free if we've got an alternative image/border as we
            only use this with check boxes where the borders are static.
         */
         if((gadg1->GadgetType & GTYP_GTYPEMASK) == GTYP_PROPGADGET)
         {                                                  /* V1.3 */
            free(gadg1->GadgetRender);
         }
         else if(!(gadg1->Flags & GFLG_GADGHIMAGE))
         {
            FreeBorders(gadg1->GadgetRender);
            FreeBorders(gadg1->SelectRender); /* Not actually used        */
         }
         
         /* Free gadget text */
         if(gadg1->GadgetText != NULL) FreeIText(gadg1->GadgetText);
         
         /* Free Special Info */
         if(gadg1->SpecialInfo != NULL) free(gadg1->SpecialInfo);
         
         /* Free actual gadget & step on */
         gadg2 = gadg1->NextGadget;
         free(gadg1);
         gadg1 = gadg2;
      }
      else
      {
         /* If we're keeping the gadget, rebuild the list */
         if(gadglist != NULL)   /* We've got some in the list already */
         {
            gadg->NextGadget = gadg1;
            gadg = gadg1;
         }
         else           /* Initialise the list */
         {
            gadg = gadglist = gadg1;
         }

         /* Step on (V1.3) */
         gadg1 = gadg1->NextGadget;
      }
   }

   /* End the list of gadgets kept (V1.3) */
   if(gadg != NULL) gadg->NextGadget = NULL;

   return(gadglist);
}

/**************************************************************************/
/*>FreeBorders(struct Border *bord)
   --------------------------------
   Input:   struct Border  *bord          Pointer to first border in list
   
   Frees a linked list of borders. This routine is called by 
   FreeSTSGadgets()
*/
int FreeBorders(struct Border *bord)
{
   struct Border *bord1,
                 *bord2;
                 
   for(bord1=bord; bord1 != NULL;)
   {
      bord2 = bord1->NextBorder;
      free(bord1->XY);
      free(bord1);
      bord1 = bord2;
   }
   return(0);
}

/**************************************************************************/
/*>FreeIText(struct IntuiText *itext)
   ----------------------------------
   Input:   struct IntuiText  *itext      Pointer to first text in list

   Frees a linked list of IntuiText. This routine is called by 
   FreeSTSGadgets()
*/
int FreeIText(struct IntuiText *itext)
{
   struct IntuiText *itext1,
                    *itext2;
                    
   for(itext1=itext; itext1 != NULL;)
   {
      itext2 = itext1->NextText;
      free(itext1);
      itext1 = itext2;
   }
   return(0);
}

/**************************************************************************/
/*>FreeSTSMenus(struct Menu *menu)
   -------------------------------
   Input:   struct Menu    *menu          Pointer to start of menu list
   
   Frees menus, items, subitems and associated IntuiText which have been
   allocated by BuildMenu() and BuildMenuItem()
*/
int FreeSTSMenus(struct Menu *menu)
{
   struct Menu       *m,
                     *m_temp;
   struct MenuItem   *p,
                     *q,
                     *mi_temp;
                     
   /* Step through menus */
   for(m=menu; m != NULL; )
   {
      /* Step through items for each menu */
      for(p=m->FirstItem; p != NULL; )
      {
         /* Step through subitems for each item */
         for(q=p->SubItem; q != NULL; )
         {
            if(q->Flags & ITEMTEXT) FreeIText(q->ItemFill);
            mi_temp = q->NextItem;
            free(q);
            q = mi_temp;
         }
         if(p->Flags & ITEMTEXT) FreeIText(p->ItemFill);
         mi_temp = p->NextItem;
         free(p);
         p = mi_temp;
      }
      m_temp = m->NextMenu;
      free(m);
      m = m_temp;
   }
   return(0);
}
