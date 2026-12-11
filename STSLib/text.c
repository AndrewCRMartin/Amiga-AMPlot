/***************************************************************************

   Program:    STSLib
   File:       text.c
   
   Version:    V1.2
   Date:       19.11.91
   Function:   Text writing routines
   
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
/*>BuildText(struct NewWindow *nw, char *text, int pen, int xpos, int ypos,
             int justification)
   ------------------------------------------------------------------------
   Input:   struct NewWindow  *nw            Pointer to NewWindow
            char              *text          Text string to use.
            int               pen            Pen to use for text.
            int               xpos           Pixel coordinates of text
            int               ypos
            int               justification  Justification  (0: left)
                                                            (1: right)
                                                            (2: centre)

   Creates text for a NewWindow structure. Since there is no way of doing
   this directly, a dummy gadget is created, if one doesn't already exist
   and the text is linked to that. The routine first creates an IntuiText 
   structure. It then searches the NewWindow's gadget list for a dummy 
   gadget at 0,0. If none is found, one is created. The IntuiText is then
   linked into the gadget's GadgetText linked list. The justification 
   flag is used to define the meaning of the pixel coordinates. If right 
   justified, the text will be positioned such that the same coordinates 
   as were used for a 1-high bool gadget may be given, such that the 
   gadget is properly labelled.

   04.03.92 V1.03 Original
*/
int BuildText(struct NewWindow *nw,
              char             *text,
              int              pen,
              int              xpos,
              int              ypos,
              int              justification)
{
   struct Gadget     *gadg,
                     *p;
   struct IntuiText  *itext,
                     *q;
   
   /* See if we've already got a dummy gadget at 0,0 */
   gadg = NULL;
   if(nw->FirstGadget != NULL)
   {
      for(p=nw->FirstGadget; p != NULL; p=p->NextGadget)
      {
         if(isDUMMY(p) && (p->LeftEdge == 0) && (p->TopEdge == 0))
         {
            gadg = p;
            break;
         }
      }
   }

   /* If not, allocate memory and link in the gadget and set up */
   if(gadg==NULL)
   {
      gadg = (struct Gadget *)malloc(sizeof(struct Gadget));
      if(gadg==NULL) Die("BuildFrame(): Unable to allocate dummy gadget memory.");
   
      /* Link the new gadget into the NewWindow structure */
      if(nw->FirstGadget == NULL)
      {
         nw->FirstGadget = gadg;
      }
      else
      {
         for(p=nw->FirstGadget; p->NextGadget != NULL; p=p->NextGadget);
         p->NextGadget = gadg;
      }
      /* Set up the gadget structure */
      gadg->NextGadget     = NULL;
      gadg->LeftEdge       = 0;
      gadg->TopEdge        = 0;
      gadg->Width          = 0;
      gadg->Height         = 0;
      gadg->Flags          = GFLG_GADGHNONE;
      gadg->Activation     = NULL;
      gadg->GadgetType     = GTYP_BOOLGADGET;
      gadg->GadgetRender   = NULL;
      gadg->SelectRender   = NULL;
      gadg->GadgetText     = NULL;
      gadg->MutualExclude  = NULL;
      gadg->SpecialInfo    = NULL;
      gadg->UserData       = NULL;
   
      /* Identify this as one of our gadgets */
      gadg->GadgetID       = STS_GADGET | STS_DUMMY;
   }
   
   itext = (struct IntuiText *)malloc(sizeof(struct IntuiText));
   if(itext==NULL) Die("BuildText(): Unable to allocate memory.");


   /* If the dummy gadget already has text attached, link this text
      into the list. Otherwise just add it deirectly.
   */
   if(gadg->GadgetText != NULL)
   {
      for(q=gadg->GadgetText; q->NextText != NULL; q=q->NextText) ;
      q->NextText = itext;
   }
   else
   {
      gadg->GadgetText = itext;
   }
   
   /* Set up itext structure */
   itext->FrontPen  = pen;
   itext->BackPen   = 0;
   itext->DrawMode  = JAM1;
   itext->ITextFont = &STS_TOPAZ80;
   itext->IText     = text;
   itext->NextText  = NULL;
   itext->TopEdge   = ypos+3;   /* +3, so will centre with a 1-height
                                    gadget specified at same position */
   
   switch(justification)
   {
   case 1:        /* Right justified */
      itext->LeftEdge = xpos - 8*strlen(text) - 3;  /* -3 to line up with
                                                       gadget. */
      break;
   case 2:        /* Centred  */
      itext->LeftEdge = xpos - 4*strlen(text);
      break;
   default:       /* Left justified (normally 0) */
      itext->LeftEdge = xpos;
      break;
   }
   
   return(0);
}

/**************************************************************************/
/*>struct IntuiText *MakeText(struct IntuiText *itext, char *text, int pen,
                              int xpos, int ypos, int justification)
   ------------------------------------------------------------------------
   I/O:     struct IntuiText  *itext         Start of existing IntuiText
                                             list. NULL, if no list exists.
   Input:   char              *text          Text string to use.
            int               pen            Pen to use for text.
            int               xpos           Pixel coordinates of text
            int               ypos
            int               justification  Justification  (0: left)
                                                            (1: right)
                                                            (2: centre)
   Returns: struct IntuiText *               Pointer to created IntuiText

   Creates an IntuiText structure linking it into a list of IntuiText
   structures, if required. The justification flag is used to define the
   meaning of the pixel coordinates. If right justified, the text will
   be positioned such that the same coordinates as were used for a 1-high
   bool gadget may be given, such that the gadget is properly labelled.
*/
struct IntuiText *MakeText(struct IntuiText *itext,
                           char             *text,
                           int              pen,
                           int              xpos,
                           int              ypos,
                           int              justification)
{
   struct IntuiText *itext1,
                    *p;
                    
   itext1 = (struct IntuiText *)malloc(sizeof(struct IntuiText));
   if(itext1==NULL) Die("MakeText(): Unable to allocate memory.");
   
   /* If itext is defined, link this text item into the list */
   if(itext!=NULL)
   {
      for(p=itext; p->NextText != NULL; p=p->NextText);
      p->NextText = itext1;
   }
   
   /* Set up itext1 structure */
   itext1->FrontPen  = pen;
   itext1->BackPen   = 0;
   itext1->DrawMode  = JAM1;
   itext1->ITextFont = &STS_TOPAZ80;
   itext1->IText     = text;
   itext1->NextText  = NULL;
   itext1->TopEdge   = ypos+3;   /* +3, so will centre with a 1-height
                                    gadget specified at same position */
   
   switch(justification)
   {
   case 1:        /* Right justified */
      itext1->LeftEdge = xpos - 8*strlen(text) - 3; /* -3 to line up with
                                                       gadget. */
      break;
   case 2:        /* Centred  */
      itext1->LeftEdge = xpos - 4*strlen(text);
      break;
   default:       /* Left justified (normally 0) */
      itext1->LeftEdge = xpos;
      break;
   }
   return(itext1);
}

