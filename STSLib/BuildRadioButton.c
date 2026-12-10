/***************************************************************************

   Program:    STSLib
   File:       BuildRadioButton.c
   
   Version:    V1.3
   Date:       18.06.93
   Function:   Build a group of mutual exclude radio buttons
   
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

***************************************************************************/
#include "sts_include.h"

/**************************************************************************/
static SHORT STS_BUTTON_VECTORS1[] =  /* The top left */
{
  13,  0,
   2,  0,
   2,  1,
   1,  1,
   1,  7,
   2,  7,
   2,  8,
   0,  6,
   0,  2
};

static SHORT STS_BUTTON_VECTORS2[] = /* The bottom right */
{
   3,  8,
  14,  8,
  14,  7,
  15,  7,
  15,  1,
  14,  1,
  14,  0,
  16,  2,
  16,  6
};

static SHORT STS_BUTTON_VECTORS3[] = /* The centre */
{
   5,  2,
  11,  2,
  12,  3,
   4,  3,
   4,  4,
  12,  4,
  12,  5,
   4,  5,
   5,  6,
  11,  6
};


static struct Border STS_BUTTON_BORDER3 = 
{
   0, 0,
   0, 0, JAM1,                      /* The centre in Pen 0 */
   10,
   STS_BUTTON_VECTORS3,
   NULL
};
   
static struct Border STS_BUTTON_BORDER2 = 
{
   0, 0,
   1, 0, JAM1,                      /* Bottom right         */
   9,
   STS_BUTTON_VECTORS2,
   &STS_BUTTON_BORDER3
};
   
static struct Border STS_BUTTON_BORDER = 
{
   0, 0,
   2, 0, JAM1,                      /* Top left             */
   9,
   STS_BUTTON_VECTORS1,
   &STS_BUTTON_BORDER2
};
   
static struct Border STS_BUTTDOWN_BORDER3 = 
{
   0, 0,
   3, 0, JAM1,                      /* The centre in Pen 3 */
   10,
   STS_BUTTON_VECTORS3,
   NULL
};
   
static struct Border STS_BUTTDOWN_BORDER2 = 
{
   0, 0,
   2, 0, JAM1,                      /* Bottom right         */
   9,
   STS_BUTTON_VECTORS2,
   &STS_BUTTDOWN_BORDER3
};
   
static struct Border STS_BUTTDOWN_BORDER = 
{
   0, 0,
   1, 0, JAM1,                      /* Top left             */
   9,
   STS_BUTTON_VECTORS1,
   &STS_BUTTDOWN_BORDER2
};


/**************************************************************************/
/*>struct Gadget *BuildRadioButton(struct NewWindow *nw, char *text,
                                   int left, int top, int textpen,
                                   int tlpen, int brpen, int selected,
                                   int justification, struct Gadget **glist)
   -------------------------------------------------------------------------
   I/O:     struct NewWindow  *nw         Pointer to new window structure
                                          to which gadget is to be joined
   Input:   char              *text       Text to associate with gagdet
            int               left        X-position of gadget
            int               top         Y-position of gadget
            int               textpen     Text pen
            int               tlpen       Top left pen
            int               brpen       Bottom right pen
            int               selected    0: unselected 1: selected
            int               justif      0: Text on the right
                                          1: Text on the left
            struct Gadget     **glist     Null terminated array of gadget
                                          pointers in this MX group
   Returns: struct Gadget *               Pointer to gadget created.
   
   Builds a radio button type gadget for mutual exclude. For a MX group,
   one and only one of the gadgets should be selected to start. The GadgetID
   is set to STS_GADGET|STS_MXGADG to indicate this is our MX gadget. The
   UserData pointer is used to point to the array of gadget pointers in this
   mutual exclude group.

   This example shows the creation of 5 MX gadgets:

   struct Gadget *mxl[6]
   ...
   mxl[0] = BuildRadioButton(nw, "Option 1", 20, 30, 0, 0, 0, 1, 0, mxl);
   mxl[1] = BuildRadioButton(nw, "Option 2", 20, 43, 0, 0, 0, 0, 0, mxl);
   mxl[2] = BuildRadioButton(nw, "Option 3", 20, 56, 0, 0, 0, 0, 0, mxl);
   mxl[3] = BuildRadioButton(nw, "Option 4", 20, 69, 0, 0, 0, 0, 0, mxl);
   mxl[4] = BuildRadioButton(nw, "Option 5", 20, 82, 0, 0, 0, 0, 0, mxl);
   mxl[5] = NULL;
   
   18.06.93 Corrected Gagdet to Gadget in cast
*/
struct Gadget *BuildRadioButton(struct NewWindow *nw,
                                char             *text,
                                int              left,
                                int              top,
                                int              textpen,
                                int              tlpen,
                                int              brpen,
                                int              selected,
                                int              justification,
                                struct Gadget    **glist)
{
   struct Gadget *gadg,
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
   
   STS_BUTTON_BORDER.FrontPen    = tlpen;
   STS_BUTTON_BORDER2.FrontPen   = brpen;
   STS_BUTTDOWN_BORDER.FrontPen  = brpen;
   STS_BUTTDOWN_BORDER2.FrontPen = tlpen;
   
   /* Allocate memory for gagdet */
   gadg = (struct Gadget *)malloc(sizeof(struct Gadget));
   if(gadg==NULL) Die("BuildRadioButton(): Unable to allocate gadget memory.");
   
   /* Link new gadget into NewWindow structure */
   if(nw->FirstGadget == NULL)
   {
      nw->FirstGadget   = gadg;
   }
   else
   {
      for(p=nw->FirstGadget; p->NextGadget != NULL; p=p->NextGadget) ;
      p->NextGadget     = gadg;
   }
   
   /* Set up gadget structure */
   gadg->NextGadget     = NULL;
   gadg->LeftEdge       = (SHORT)left;
   gadg->TopEdge        = (SHORT)top;
   gadg->Width          = 16;
   gadg->Height         = 8;
   gadg->GadgetType     = GTYP_BOOLGADGET;
   gadg->GadgetRender   = &STS_BUTTON_BORDER;
   gadg->SelectRender   = &STS_BUTTDOWN_BORDER;
   gadg->MutualExclude  = NULL;
   gadg->SpecialInfo    = NULL;
   gadg->UserData       = (APTR)glist;
   gadg->Activation     = GACT_RELVERIFY;
   
   /* Identify this as one of our gadgets */
   gadg->GadgetID       = STS_GADGET | STS_MXGADG;
   
   if(selected)         gadg->Flags = GFLG_GADGHIMAGE | GFLG_SELECTED;
   else                 gadg->Flags = GFLG_GADGHIMAGE;
   
   /* Place text next to gadget */
   if(text!=NULL && strlen(text))
      MakeCheckText(gadg, text, textpen, justification);
   else
      gadg->GadgetText  = NULL;
      
   return(gadg);
}
