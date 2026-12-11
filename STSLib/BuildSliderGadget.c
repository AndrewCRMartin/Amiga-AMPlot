/***************************************************************************

   Program:    STSLib
   File:       BuildSliderGadget.c
   
   Version:    V1.3
   Date:       18.06.93
   Function:   Build a slider gadget & support routines
   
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
/*>struct Gadget *BuildSliderGadget(struct NewWindow *nw, int left, int top,
                                    int size, int max, int nstep, int level,
                                    int tlpen, int brpen, int orientation)
   -------------------------------------------------------------------------
   I/O:     struct NewWindow  *nw         Pointer to new window structure
                                          to which gadget is to be joined
   Input:   int               left        X-position of gadget
            int               top         Y-position of gadget
            int               size        Pixel length of gadget
            int               max         Max value on slider (which runs
                                          from 0).
            int               nstep       Number of steps (if 0, defaults
                                          to max+1)
            int               level       Initial slider position (0--max)
            int               tlpen       Top left pen (0: default)
            int               brpen       Bottom right pen (0: default)
            int               orientation 0: Horizontal
                                          1: Vertical
   Returns: struct Gadget *               Pointer to gadget created.
   
   Builds a slider gadget. The orientation specified whether the slider is
   horizontal or vertical: the size gives its width or height respectively.
   The values run from 0 to max and nstep should therefore normally be
   max + 1 (e.g. if the slider represents values from 0-15, nstep would be
   16). nstep defaults to max+1 if it is set to 0. Level gives the initial
   slider position and should be given a value between 0 and max.
   Note that vertical sliders have 0 at the TOP!
*/
struct Gadget *BuildSliderGadget(struct NewWindow *nw,
                                 int              left,
                                 int              top,
                                 int              size,
                                 int              max,
                                 int              nstep,
                                 int              level,
                                 int              tlpen,
                                 int              brpen,
                                 int              orientation)
{
   struct Gadget *gadg,
                 *p;
                 
   left += 4;  /* To account for borders */
   top  += 2;
                 
   /* Calculate pans */
   if(tlpen==0 && brpen==0)
   {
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
   
   /* If the number of steps hasn't been specified, assume it's 1 more
      than the max value on the slider (which runs from 0)
   */
   if(nstep==0)   nstep = max + 1;
   if(level>max)  level = max;
   
   /* Allocate memory for Gadget structure */
   gadg = (struct Gadget*)malloc(sizeof(struct Gadget));
   if(gadg==NULL)Die("BuildSliderGadget(): Unable to allocate memory.");
   
   /* Allocate some space for an image (we don't need to initialize
      the image structure itself as this is done by Intuition when
      the AUTOKNOB flag is set.
   */
   gadg->GadgetRender = (struct Image *)malloc(sizeof(struct Image));
   if(gadg->GadgetRender == NULL)
      Die("BuildSliderGadget(): Unable to allocate memory.");

   /* Link into NewWindow structure */
   if(nw->FirstGadget == NULL)
   {
      nw->FirstGadget = gadg;
   }
   else
   {
      for(p=nw->FirstGadget; p->NextGadget != NULL; p=p->NextGadget);
      p->NextGadget = gadg;
   }
   
   /* Set up gadget structure */
   gadg->NextGadget     = NULL;
   gadg->LeftEdge       = (SHORT)left;
   gadg->TopEdge        = (SHORT)top;
   gadg->GadgetType     = GTYP_PROPGADGET;
   gadg->SelectRender   = NULL;
   gadg->MutualExclude  = NULL;
   gadg->Activation     = GACT_RELVERIFY;
   gadg->UserData       = NULL;
   gadg->Flags          = NULL;
   gadg->GadgetText     = NULL;
   
   if(orientation)
   {
      gadg->Height      = (SHORT)size;
      gadg->Width       = 8;
   }
   else
   {
      gadg->Height      = 8;
      gadg->Width       = (SHORT)size;
   }
   
   /* Identify as one of our gadgets */
   gadg->GadgetID       = STS_GADGET;
   
   /* Fill in border */
   MakePropBorder(gadg, tlpen, brpen);
   
   /* Fill in special info */
   MakePropInfo(gadg, max, nstep, level, orientation);
   
   return(gadg);
}

/**************************************************************************/
/*>MakePropInfo(struct Gadget *gadg, int max, int nstep, 
                int level, int orientation)
   -----------------------------------------------------
   I/O:     struct Gadget  *gadg          Gadget for which prop info must
                                          be created.
   Input:   int            max            Max value reresented by slider
            int            nstep          Number of slider steps
            int            level          Initial slider level
            int            orientation    0: Horizontal,
                                          1: Vertical

   Creates the PropInfo structure for a slider gadget and links it to the
   gadget. This is called by BuildSliderGadget().
   
   18.06.93 Added casts to (USHORT) on -1's
*/
int MakePropInfo(struct Gadget *gadg,
                 int           max,
                 int           nstep,
                 int           level,
                 int           orientation)
{
   struct PropInfo *PInfo;
   
   PInfo = (struct PropInfo *)malloc(sizeof(struct PropInfo));
   if(PInfo==NULL) Die("MakePropInfo(): Unable to allocate memory.");
   
   /* Link special info into gadget */
   gadg->SpecialInfo = PInfo;
   
   /* Set up PropInfo data */
   if(orientation)
   {
      PInfo->Flags      = AUTOKNOB|FREEVERT|PROPBORDERLESS;
      PInfo->HorizPot   = 0;
      PInfo->VertPot    = level*65534/max;
      PInfo->HorizBody  = (USHORT)-1;
      PInfo->VertBody   = 65534/nstep;
   }
   else
   {
      PInfo->Flags      = AUTOKNOB|FREEHORIZ|PROPBORDERLESS;
      PInfo->HorizPot   = level*65534/max;
      PInfo->VertPot    = 0;
      PInfo->HorizBody  = 65534/nstep;
      PInfo->VertBody   = (USHORT)-1;
   }
   
   return(0);
}
   
                   
/**************************************************************************/
/*>MakePropBorder(struct Gadget *parent, int tlpen, int brpen)
   -----------------------------------------------------------
   I/O:     struct Gadget  *parent        Slider gadget for which border is
                                          to be created
            int            tlpen          Top left pen
            int            brpen          Bottom right pen

   Makes a border for a slider gadget. Normally this is created
   automatically by Intuition---one doesn't get to link a nice 3D border to
   the gadget structure. Thus this routine specifies the slider gadget to be 
   borderless and links another gadget to it placed just to the top left of
   the slider, but with zero size. The 3D border is linked to this.
*/
int MakePropBorder(struct Gadget    *parent,
                   int              tlpen,
                   int              brpen)
{
   struct Gadget        *gadg;

   /* Allocate memory for Gadget Structure */
   gadg = (struct Gadget *)malloc(sizeof(struct Gadget));
   if(gadg==NULL) Die("MakePropBorder(): Unable to allocate gadget memory.");
   
   /* Link the new gadget into the NewWindow structure */
   parent->NextGadget   = gadg;
   
   /* Set up the gadget structure */
   gadg->NextGadget     = NULL;
   gadg->LeftEdge       = parent->LeftEdge - 3;
   gadg->TopEdge        = parent->TopEdge  - 2;
   gadg->Width          = parent->Width    + 6;
   gadg->Height         = parent->Height   + 4;
   gadg->GadgetType     = GTYP_BOOLGADGET;
   gadg->SelectRender   = NULL;
   gadg->MutualExclude  = NULL;
   gadg->SpecialInfo    = NULL;
   gadg->UserData       = NULL;
   gadg->Flags          = GFLG_GADGHNONE;
   gadg->Activation     = NULL;
   gadg->GadgetText     = NULL;
   
   /* Identify this as one of our dummy gadgets */
   gadg->GadgetID       = STS_GADGET | STS_DUMMY;
   
   /* Fill in borders */
   MakeGadgBorder(gadg,tlpen,brpen);

   /* Reset size to 0 */
   gadg->Width          = 0;
   gadg->Height         = 0;
   
   return(0);
}

