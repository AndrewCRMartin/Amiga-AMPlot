/***************************************************************************

   Program:    STSLib
   File:       Handlers.c
   
   Version:    V1.2
   Date:       19.11.91
   Function:   Routines to handle STS cycle and radio button gadgets
   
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
   11.12.26 Function definitions in ANSI style: return types given (int
            where there was none), parameters declared in the list

***************************************************************************/
#include "sts_include.h"

/**************************************************************************/
/*>HandleMXGadget(struct Window *wind, struct Gadget *gadg)
   --------------------------------------------------------
   Input:   struct Window     *wind       Pointer to window containing
                                          gadgets
            struct Gadget     *gadg       Pointer to clicked gadget
            
   Handles mutual exclude on a gadget. Will simply return if this is not
   an MX gadget. Should be called in the IDCMP loop to change the
   gadget's status.
*/
int HandleMXGadget(struct Window *wind,
                   struct Gadget *gadg)
{
   struct Gadget *prev,
                 *p,
                 **glist;
   int           i;
                 
   if(gadg==NULL) return(0);
   
   /* If it's one of our MX gadgets */
   if(isMX(gadg))
   {
      /* Step through attached list of gadgets to find the selected one */
      prev = NULL;
      glist = gadg->UserData;
      for(i=0, p=glist[i]; p != NULL; p=glist[++i])
      {
         if(p->Flags & GFLG_SELECTED)
         {
            prev = p;
            break;
         }
      }
      if(prev!=NULL && prev!=gadg) SwitchMXGads(wind, gadg, prev);
   }
   return(0);
}


/***************************************************************************/
/*>SwitchMXGads(struct Window *win, struct Gadget *gad1, struct Gadget *gad2)
   --------------------------------------------------------------------------
      Input:   struct Window  *win           Window containing gadgets
            struct Gadget  *gad1          Pointer to gadget
            struct Gadget  *gad2          Pointer to gadget
            
   Selects gad1 and deselects gad2. Called by HandleMXGadget().
*/
int SwitchMXGads(struct Window *win,
                 struct Gadget *gad1,
                 struct Gadget *gad2)
{
   /* Select(!) gad2 and refresh*/
   if(win) RemoveGadget(win, gad2);
   gad2->Flags |= GFLG_SELECTED;
   if(win)
   {
      AddGadget(win, gad2, -1L);
      RefreshGadgets(gad2, win, NULL);
   }
   
   /* Selct gad1, deselect gad2 and refresh */
   if(win) RemoveGadget(win, gad1);
   gad1->Flags |= GFLG_SELECTED;
   if(win)
   {
      AddGadget(win, gad1, -1L);
      RemoveGadget(win, gad2);
   }
   gad2->Flags &= ~GFLG_SELECTED;
   if(win)
   {
      AddGadget(win, gad2, -1L);
      RefreshGadgets(gad1, win, NULL);
   }
   
   return(0);
}


/**************************************************************************/
/*>HandleCycleGadget(struct Window *wind, struct Gadget *gadg)
   -----------------------------------------------------------
   Input:   struct Window     *wind          Pointer to window containing
                                             gadget.
            struct Gadget     *gadg          Gadget to handle
   
   Handles cycling of a cycle gadget. Will simply return if this is not a
   STS cycle gadget. Should be called in the IDCMP loop to change the
   gadget's status.
*/
int HandleCycleGadget(struct Window *wind,
                      struct Gadget *gadg)
{
   struct STS_Cycle  *cycle_info;
   struct IntuiText  *itext;
   int               pen;
   
   /* If it's one of our cycle gadgets */
   if(isCYCLE(gadg))
   {
      /* Switch gadget text */
      RemoveGadget(wind, gadg);
      cycle_info = (struct STS_Cycle *)gadg->UserData;
      (cycle_info->current)++;
      if(cycle_info->current >= cycle_info->ntext)
         cycle_info->current = 0;
      itext = gadg->GadgetText;
      
      /* Clear current text-redraw with text in pen 0 */
      pen = itext->FrontPen;
      itext->FrontPen = 0;
      AddGadget(wind, gadg, -1L);
      RefreshGadgets(gadg, wind, NULL);
      
      /* Reset pen and change text */
      RemoveGadget(wind, gadg);
      itext->FrontPen = pen;
      itext->IText    = cycle_info->text[cycle_info->current];
      itext->LeftEdge = 10 + (gadg->Width - 
                        8*strlen(cycle_info->text[cycle_info->current]))/2;
      
      AddGadget(wind, gadg, -1L);
      RefreshGadgets(gadg, wind, NULL);
   }
   return(0);
}


/**************************************************************************/
/*>HandleSTSGadget(struct Window *wind, struct Gadget *gadg)
   ---------------------------------------------------------
   Input:   struct Window     *wind          Pointer to window containing
                                             gadget.
            struct Gadget     *gadg          Gadget to handle
   
   Handles mutual exclude of MX gadgets or cycling of cycle gadgets. Will 
   simply return if this is not an STS MX or cycle gadget. Should be called 
   in the IDCMP loop to change the gadget's status. Calls HandleMXGadget()
   or HandleCycleGadget() as appropriate.
*/
int HandleSTSGadget(struct Window *wind,
                    struct Gadget *gadg)
{
   if(isCYCLE(gadg))
      HandleCycleGadget(wind, gadg);
   else if(isMX(gadg))
      HandleMXGadget(wind, gadg);
      
   return(0);
}
   

/**************************************************************************/
/*>int CycleChoice(struct Gadget *gadg)
   ------------------------------------
   Input:   struct Gadget     *gadg          Pointer to cycle gadget
   Returns: int                              Current gadget choice number
   
   Returns the current setting of a cycle gadget. Returns -1 if this is not
   a cycle gadget.
*/
int CycleChoice(struct Gadget *gadg)
{
   struct STS_Cycle *cycle_info;
   
   if(isCYCLE(gadg))
   {
      cycle_info = (struct STS_Cycle *)gadg->UserData;
      return(cycle_info->current);
   }
   return(-1);
}
/**************************************************************************/
/*>int MXChoice(struct Gadget **glist)
   -----------------------------------
   Input:   struct Gadget     **glist        An array of gadget pointers
   Returns: int                              Current gadget choice number
   
   Returns the current setting of a group of MX gadgets. Returns -1 if 
   the array has not been initialised, this is not an MX gadget, or the
   active gadget cannot be found
*/
int MXChoice(struct Gadget **glist)
{
   struct Gadget *p;
   int           i;
                 
   if(glist==NULL || glist[0]==NULL) return(-1);
   
   /* Check the first gadget in the array is one of our MX gadgets */
   if(isMX(glist[0]))
   {
      /* Step through the array of gadgets to find the selected one */
      for(i=0, p=glist[i]; p != NULL; p=glist[++i])
      {
         if(p->Flags & GFLG_SELECTED) return(i);
      }
   }
   return(-1);

}


