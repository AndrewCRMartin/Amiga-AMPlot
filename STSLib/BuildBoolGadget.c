/***************************************************************************

   Program:    STSLib
   File:       BuildBoolGadget.c
   
   Version:    V1.2
   Date:       19.11.91
   Function:   Build 3D-look boolean gadgets & support routines
   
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
/*>struct Gadget *BuildBoolGadget(struct NewWindow *nw, char *text,
                                  int left, int top, int xsize, int ysize,
                                  int textpen, int tlpen, int brpen,
                                  int toggle, int selected)
   -----------------------------------------------------------------------
   I/O:     struct NewWindow *nw       NewWindow to build
   Input:   char             *text     Gadget text
            int              left      Left pos  0:centre, -1:left, -2:right
               int              top       Top pos  -1:bottom
            int              xsize     Width  in chars (0: based on text)
            int              ysize     Height in chars
            int              textpen   Text pen          (0: standard)
            int              tlpen     Top-left pen      (0: standard)
            int              brpen     Bottom-right pen  (0: standard)
            int              toggle    1: Toggle type gadget
            int              selected  1: Selected state (toggle gadget)
   Returns: struct Gadget *            Gadget created.
   
   Builds a boolean gadget with 3D borders onto a NewWindow structure. Sets 
   the uppermost bit in the GadgetID to identify this as one of our STS 
   gadgets. If standard pens are selected, these will be OS version 
   dependent. 
   
   
*/
struct Gadget *BuildBoolGadget(struct NewWindow *nw,
                               char             *text,
                               int              left,
                               int              top,
                               int              xsize,
                               int              ysize,
                               int              textpen,
                               int              tlpen,
                               int              brpen,
                               int              toggle,
                               int              selected)
{
   struct Gadget     *gadg,
                     *p;
   int               rel_right   = 0,
                     rel_bottom  = 0;

   /* Convert size in characters to pixels */
   if(!xsize)  xsize = (text) ? (8 * strlen(text) + 19) : 19;
   else        xsize = 8 * xsize + 19;
   if(!ysize)  ysize = 14;
   else        ysize = 8 * ysize + 6;

   /* Calculate Pens */
   if(textpen==0 && tlpen==0 && brpen==0)
   {
      textpen = 1;
      if(IntuitionBase->LibNode.lib_Version >= 36)
      {
         tlpen = 2;
         brpen = 1;
      }
      else
      {
         tlpen = 1;
         brpen = 2;
      }
   }

   /* Calculate Position */
   switch(left)
   {
   case 0:                             /* Centre                  */
      left = nw->Width/2 - xsize/2;
      break;
   case -1:                            /* Standard left position  */
      left = 12;
      break;
   case -2:                            /* Standard right position */
      rel_right = 1;
      if((nw->Flags & WFLG_SIZEGADGET) && !(nw->Flags & WFLG_SIZEBBOTTOM))
         left = -(xsize + 28);
      else
         left = -(xsize + 12);
      
      break;
   default:
      left++;
      break;
   }
   
   switch(top)
   {
   case -1:                            /* Standard bottom         */
      rel_bottom = 1;
      if((nw->Flags & WFLG_SIZEGADGET) && (nw->Flags & WFLG_SIZEBBOTTOM))
         top = -(ysize + 16);
      else
         top = -(ysize + 8);
      break;
   default:
      break;
   }
   
   /* Check gadget will fit in the window */
   if(left + xsize > nw->Width || top + ysize > nw->Height)
      Die("BuildBoolGadget(): Needs larger window!");
      
   /* Allocate memory for Gadget Structure */
   gadg = (struct Gadget *)malloc(sizeof(struct Gadget));
   if(gadg==NULL) Die("BuildBoolGadget(): Unable to allocate gadget memory.");
   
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
   gadg->LeftEdge       = (SHORT)left;
   gadg->TopEdge        = (SHORT)top;
   gadg->Width          = (SHORT)xsize;
   gadg->Height         = (SHORT)ysize;
   gadg->GadgetType     = GTYP_BOOLGADGET;
   gadg->SelectRender   = NULL;
   gadg->MutualExclude  = NULL;
   gadg->SpecialInfo    = NULL;
   gadg->UserData       = NULL;
   
   /* Identify this as one of our gadgets */
   gadg->GadgetID       = STS_GADGET;

   if(selected)         gadg->Flags = GFLG_GADGHCOMP|GFLG_SELECTED;
   else                 gadg->Flags = GFLG_GADGHCOMP;

   if(toggle)           gadg->Activation = GACT_TOGGLESELECT|GACT_RELVERIFY;
   else                 gadg->Activation = GACT_RELVERIFY;
   
   /* If gadget is relative to right, or bottom, correct flags */
   if(rel_bottom)       gadg->Flags |= GFLG_RELBOTTOM;
   if(rel_right)        gadg->Flags |= GFLG_RELRIGHT;

   /* Fill in borders */
   MakeGadgBorder(gadg,tlpen,brpen);
   
   /* Fill in text */
   if(text!=NULL && strlen(text))
      MakeGadgText(gadg,text,textpen);
   else
      gadg->GadgetText = NULL;
   
   return(gadg);
}

/**************************************************************************/
/*>MakeGadgText(struct Gadget *gadg, char *text, int textpen)
   ----------------------------------------------------------
   I/O:     struct Gadget  *gadg          Gadget to which text is to be
                                          linked
   Input:   char           *text          Text string to place in gadget
            int            textpen        Pen to use for text
            
   Creates an IntuiText structure and links it to the gadget. The text will
   be placed correctly to place it in the middle of the gadget. This is 
   called by BuildBoolGadget().
*/
int MakeGadgText(struct Gadget *gadg,
                 char          *text,
                 int           textpen)
{
   struct IntuiText *itext;
   
   itext = gadg->GadgetText = (struct IntuiText *)
                                 malloc(sizeof(struct IntuiText));
   if(itext==NULL) Die("MakeGadgText(): Unable to allocate memory");
   itext->FrontPen   = textpen;
   itext->BackPen    = 0;
   itext->DrawMode   = JAM1;
   itext->LeftEdge   = (gadg->Width - 8 * strlen(text))/2;
   itext->TopEdge    = (gadg->Height - 7)/2;
   itext->ITextFont  = &STS_TOPAZ80;
   itext->IText      = text;
   itext->NextText   = NULL;

   return(0);
}

/**************************************************************************/
/*>MakeGadgBorder(struct Gadget *gadg, int tlpen, int brpen)
   ---------------------------------------------------------
   I/O:     struct Gadget  *gadg          Gadget to which border is to be 
                                          linked
   Input:   int            tlpen          Top-left pen
            int            brpen          Bottom-right pen
            
   Creates a 3D border for a boolean type gadget. The pens must be specfied
   correctly. This is called by BuildBoolGadget().
*/
int MakeGadgBorder(struct Gadget *gadg,
                   int           tlpen,
                   int           brpen)
{
   struct Border *bord1,
                 *bord2;
   int           xsize,
                 ysize;
                 
   xsize = gadg->Width  - 4;
   ysize = gadg->Height - 2;
                 
   bord1 = gadg->GadgetRender = (APTR)malloc(sizeof(struct Border));
   if(bord1==NULL) Die("MakeGadgBorder(): Unable to allocate memory");
   bord2 = bord1->NextBorder = (struct Border *)
                                  malloc(sizeof(struct Border));
   if(bord2==NULL) Die("MakeGadgBorder(): Unable to allocate memory");
   bord2->NextBorder = NULL;
   
   /* Fill in Border structure */
   bord1->LeftEdge   = bord2->LeftEdge = 1;
   bord1->TopEdge    = bord2->TopEdge  = 0;
   bord1->BackPen    = bord2->BackPen  = 0;
   bord1->FrontPen   = tlpen;
   bord2->FrontPen   = brpen;
   bord1->DrawMode   = bord2->DrawMode = JAM1;
   bord1->Count      = bord2->Count    = 5;
   
   bord1->XY = (SHORT *)malloc(10*sizeof(SHORT));
   bord2->XY = (SHORT *)malloc(10*sizeof(SHORT));
   if(bord1->XY == NULL || bord2->XY == NULL)
      Die("MakeGadgBorder(): Unable to allocate memory");
   xsize++;
   ysize++;
   bord1->XY[0] = xsize;
   bord1->XY[1] = 0;
   bord1->XY[2] = 0;
   bord1->XY[3] = 0;
   bord1->XY[4] = 0;
   bord1->XY[5] = ysize-1;
   bord1->XY[6] = -1;
   bord1->XY[7] = ysize;
   bord1->XY[8] = -1;
   bord1->XY[9] = 0;

   bord2->XY[0] = 0;
   bord2->XY[1] = ysize;
   bord2->XY[2] = xsize;
   bord2->XY[3] = ysize;
   bord2->XY[4] = xsize;
   bord2->XY[5] = 1;
   bord2->XY[6] = xsize+1;
   bord2->XY[7] = 0;
   bord2->XY[8] = xsize+1;
   bord2->XY[9] = ysize;
   
   return(0);
}

