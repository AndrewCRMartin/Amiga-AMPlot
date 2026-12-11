/***************************************************************************

   Program:    STSLib
   File:       BuildCheckBox.c
   
   Version:    V1.3
   Date:       18.06.93
   Function:   Build an on/off check box.
   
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
   V1.0  19.11.91 Original
   V1.2  14.05.92 Modified release to include revisions V1.01-V1.08
   V1.3  18.06.93 Modifications for SAS/C V6.1
   11.12.26 Function definitions in ANSI style: return types given (int
            where there was none), parameters declared in the list
   
***************************************************************************/
#include "sts_include.h"

/**************************************************************************/

static SHORT STS_CHECK_VECTORS1[] = 
{
   24,  0,
    1,  0,
    1,  9,
    0, 10,
    0,  0
};

static SHORT STS_CHECK_VECTORS2[] = 
{
    1, 10,
   25, 10,
   25,  0,
   24,  1,
   24,  9
};
   
static struct Border STS_CHECK_BORDER2 = 
{
   1, 0,
   2, 0, JAM1,
   5, 
   STS_CHECK_VECTORS2,
   NULL
};

static struct Border STS_CHECK_BORDER1 = 
{
   1, 0,
   1, 0, JAM1,
   5, 
   STS_CHECK_VECTORS1,
   &STS_CHECK_BORDER2
};

static SHORT STS_CHECKED_VECTORS[] =    /* The tick */
{
    8, 5,
   10, 5,
    9, 6,
   11, 6,
   10, 7,
   12, 7,
   11, 8,
   13, 8,
   19, 2,
   20, 2,
   18, 2,
   13, 7
};

static struct Border STS_CHECK_BORDER = 
{
   0, 0,
   0, 0, JAM1,             /* Draw the tick in Pen 0 */
   12,
   STS_CHECKED_VECTORS,
   &STS_CHECK_BORDER1
};

static struct Border STS_CHECKED_BORDER = 
{
   0, 0,
   1, 0, JAM1,             /* Draw the tick in Pen 1 */
   12,
   STS_CHECKED_VECTORS,
   &STS_CHECK_BORDER1
};


/**************************************************************************/
/*>struct Gadget *BuildCheckBox(struct NewWindow *nw, char *text,
                                int left, int top, int textpen, int tlpen,
                                int brpen, int selected, int justif)
   -----------------------------------------------------------------------
   I/O:     struct NewWindow  *nw         Pointer to new window structure
                                          to which gadget is to be joined
   Input:   char              *text       Text to be placed next to gadget
            int               left        X-position of gadget
            int               top         Y-position of gadget
            int               textpen     Text pen          (0: standard)
            int               tlpen       Top-left pen      (0: standard)
            int               brpen       Bottom-right pen  (0: standard)
            int               selected    1: Already checked
            int               justif      0: Left justified text
                                          1: Right justified text
   Returns: struct Gadget *               Pointer to gadget created.
   
   Builds a check box, placing the assiociated text next to it. With left
   justified text, the text will be placed to the right of the check box;
   with right justified text, the text will be placed to the left of the
   text. In both cases, the coordinates specify the top left of the gadget.
   The pens must all equal 0 for the automatic pen selection to take effect.
   The STS_CHECKYSTEP (=13) constant neatly spaces check boxes along the 
   Y-axis. The checkbox has dimensions 26 x 11.

   18.06.93 Corrected Gagdet to Gadget in cast
*/
struct Gadget *BuildCheckBox(struct NewWindow *nw,
                             char             *text,
                             int              left,
                             int              top,
                             int              textpen,
                             int              tlpen,
                             int              brpen,
                             int              selected,
                             int              justif)
{
   struct Gadget  *gadg,
                  *p;

   /* Calculate pens */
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
   
   STS_CHECK_BORDER1.FrontPen  = tlpen;
   STS_CHECK_BORDER2.FrontPen  = brpen;
   STS_CHECKED_BORDER.FrontPen = textpen;
   
   /* Allocate memory for gadget structure */
   gadg = (struct Gadget *)malloc(sizeof(struct Gadget));
   if(gadg==NULL)Die("BuildCheckBox(): Unable to allocate gadget memory.");
   
   /* Link the new gadget into the NewWindow structure */
   if(nw->FirstGadget == NULL)
   {
      nw->FirstGadget = gadg;
   }
   else
   {
      for(p=nw->FirstGadget; p->NextGadget != NULL; p=p->NextGadget) ;
      p->NextGadget = gadg;
   }
   
   /* Set up the gadget structure */
   gadg->NextGadget     = NULL;
   gadg->LeftEdge       = (SHORT)left;
   gadg->TopEdge        = (SHORT)top;
   gadg->Width          = 26;
   gadg->Height         = 11;
   gadg->GadgetType     = GTYP_BOOLGADGET;
   gadg->GadgetRender   = &STS_CHECK_BORDER;
   gadg->SelectRender   = &STS_CHECKED_BORDER;
   gadg->MutualExclude  = NULL;
   gadg->SpecialInfo    = NULL;
   gadg->UserData       = NULL;
   gadg->Activation     = GACT_TOGGLESELECT | GACT_RELVERIFY;
   
   /* Identify this as one of our gadgets */
   gadg->GadgetID       = STS_GADGET;
   
   if(selected)         gadg->Flags = GFLG_GADGHIMAGE | GFLG_SELECTED;
   else                 gadg->Flags = GFLG_GADGHIMAGE;
   
   /* Place text next to gadget */
   if(text!=NULL && strlen(text))
      MakeCheckText(gadg, text, textpen, justif);
   else
      gadg->GadgetText = NULL;
      
   return(gadg);
}

/**************************************************************************/
/*>MakeCheckText(struct Gadget *gadg, char *text, int textpen, int justif)
   -----------------------------------------------------------------------
   Input:   struct Gadget  *gadg          Gadget to which text is to be
                                          linked
            char           *text          Text string to place by gadget
            int            textpen        Pen to use for text
            int            justification  Text justification

   Creates an IntuiText structure and links it to the gadget. The text will
   be placed correctly to place it to the right or left of the gadget. 
   This is called by MakeCheckBox().
*/
int MakeCheckText(struct Gadget *gadg,
                  char          *text,
                  int           textpen,
                  int           justif)
{  
   struct IntuiText *itext;
   
   itext = gadg->GadgetText = (struct IntuiText *)
                                 malloc(sizeof(struct IntuiText));
   if(itext==NULL) Die("MakeCheckText(): Unable to allocate memory");
   
   itext->FrontPen   = textpen;
   itext->BackPen    = 0;
   itext->DrawMode   = JAM1;
   itext->TopEdge    = 2;
   itext->ITextFont  = &STS_TOPAZ80;
   itext->IText      = text;
   itext->NextText   = NULL;

   if(justif)  /* To the left of the check box  */
      itext->LeftEdge   = -(8*strlen(text) + 3);
   else        /* To the right of the check box */
      itext->LeftEdge   = gadg->Width+3;

   
   return(0);
}
