/***************************************************************************

   Program:    STSLib
   File:       BuildCycleGadget.c
   
   Version:    V1.2
   Date:       19.11.91
   Function:   Build a cycle gadget & support routines
   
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

static SHORT STS_CYCLE_VECTORS1[] =        /* The cyclic arrow     */
{
   14,  9,
   13,  9,
   13, 10,
    7, 10,
    7,  3,
    6,  3,
    6,  9,
    7,  2,
   13,  2,
   13,  7,
   11,  5,
   16,  5,
   14,  7,
   14,  3
};

static SHORT STS_CYCLE_VECTORS2[] =        /* The lines            */
{
   20,  2,
   20, 11
};


static struct Border STS_CYCLE_BORDER3 =
{
   1, 0,
   2, 0, JAM1,
   2,
   STS_CYCLE_VECTORS2,
   NULL
};
   
static struct Border STS_CYCLE_BORDER2 =
{
   0, 0,
   1, 0, JAM1,
   2,
   STS_CYCLE_VECTORS2,
   &STS_CYCLE_BORDER3
};
   
static struct Border STS_CYCLE_BORDER =
{
   0, 0,
   1, 0, JAM1,
   14,
   STS_CYCLE_VECTORS1,
   &STS_CYCLE_BORDER2
};
   


/**************************************************************************/
/*>struct Gadget *BuildCycleGadget(struct NewWindow *nw, char *textarray[],
                                   int left, int top, int size,
                                   int textpen, int tlpen, int brpen)
   ------------------------------------------------------------------------
   I/O:     struct NewWindow  *nw            Pointer to NewWindow to which
                                             gadget is to be linked
            char              *textarray[]   Array of string pointers
            int               left           X-position of gadget
                                             0: Centre, -1: Left -2: Right
            int               top            Y-position of gadget
                                             -1: Bottom
            int               size           Size in characters
            int               textpen        Text pen         (0: standard)
            int               tlpen          Top left pen     (0: standard)
            int               brpen          Bottom right pen (0: standard)
   Returns: struct Gadget *                  Pointer to built gadget.
   
   Builds a cycle gadget. The pens must all be 0 to obtain standard colours.
   The character size can be set to 0 for width to be dictated by the widest
   string. 

   The text array should be initialised thus:
   char *tarray2[] =
        {
           "This is a long one",
           "Short",
           "In between!",
           NULL
        };

   N.B. Uses the UserData area of the Gadget structure.
   The gadget has dimensions:
   Width:   8*size + 44
   Height:  14
*/
struct Gadget *BuildCycleGadget(struct NewWindow *nw,
                                char             *textarray[],
                                int              left,
                                int              top,
                                int              size,
                                int              textpen,
                                int              tlpen,
                                int              brpen)
{
   struct Gadget     *gadg,
                     *p;
   int               rel_right   = 0,
                     rel_bottom  = 0,
                     maxlen      = 0,
                     j;

   /* Convert size in characters to pixels */
   if(!size)
   {
      for(j=0; textarray[j]; j++)
         if(strlen(textarray[j]) > maxlen) maxlen = strlen(textarray[j]);
      size = maxlen*8 + 44;
   }
   else
   {
      size = 8 * size + 44;
   }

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
      left = nw->Width/2 - size/2;
      break;
   case -1:                            /* Standard left position  */
      left = 12;
      break;
   case -2:                            /* Standard right position */
      rel_right = 1;
      if((nw->Flags & WFLG_SIZEGADGET) && !(nw->Flags & WFLG_SIZEBBOTTOM))
         left = -(size + 28);
      else
         left = -(size + 12);
      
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
         top = -30;
      else
         top = -22;
      break;
   default:
      break;
   }
   
   /* Allocate memory for Gadget Structure */
   gadg = (struct Gadget *)malloc(sizeof(struct Gadget));
   if(gadg==NULL) Die("BuildCycleGadget(): Unable to allocate gadget memory.");
   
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
   gadg->Width          = (SHORT)size;
   gadg->Height         = 14;
   gadg->GadgetType     = GTYP_BOOLGADGET;
   gadg->SelectRender   = NULL;
   gadg->MutualExclude  = NULL;
   gadg->SpecialInfo    = NULL;
   gadg->UserData       = NULL;
   gadg->Flags          = GFLG_GADGHCOMP;
   gadg->Activation     = GACT_RELVERIFY;
   
   /* Identify this as one of our gadgets */
   gadg->GadgetID       = STS_GADGET | STS_CYCLE;

   /* If gadget is relative to right, or bottom, correct flags */
   if(rel_bottom)       gadg->Flags |= GFLG_RELBOTTOM;
   if(rel_right)        gadg->Flags |= GFLG_RELRIGHT;

   /* Fill in borders */
   MakeCycleBorder(gadg,textpen,tlpen,brpen);
   
   /* Fill in text */
   if(textarray[0]!=NULL && strlen(textarray[0]))
      MakeCycleText(gadg,textarray,textpen);
   else
      gadg->GadgetText = NULL;
   
   return(gadg);
}
   

/**************************************************************************/
/*>MakeCycleBorder(struct Gadget *gadg, int textpen, int tlpen, int brpen)
   -----------------------------------------------------------------------
   Input:   struct Gadget  *gadg          Pointer to gadget
            int            textpen        Text pen (used for cyclic arrow)
            int            tlpen          Top left pen
            int            brpen          Bottom right pen
            
   Creates the border for a cycle gadget (including the cyclic arrow).
   Called by BuildCycleGadget()
*/
int MakeCycleBorder(struct Gadget *gadg,
                    int           textpen,
                    int           tlpen,
                    int           brpen)
{
   struct Border *bord;
   
   MakeGadgBorder(gadg, tlpen, brpen);
   bord = (struct Border *)gadg->GadgetRender;

   STS_CYCLE_BORDER.FrontPen    = textpen;
   STS_CYCLE_BORDER2.FrontPen   = brpen;
   STS_CYCLE_BORDER3.FrontPen   = tlpen;
   bord->NextBorder->NextBorder = &STS_CYCLE_BORDER;
   
   return(0);
}


/**************************************************************************/
/*>MakeCycleText(struct Gadget *gadg, char *textarray[], int textpen)
   ------------------------------------------------------------------
   Input:   struct Gadget  *gadg          Pointer to gadget
            char           *textarray[]   Array of pointers to strings
            int            textpen        Text pen
   
   Creates an IntuiText structure for text in a cycle gadget and sets
   UserData to point to an STS_Cycle structure which points to the rest of 
   the strings and contins the current choice and number of choices.
*/
int MakeCycleText(struct Gadget *gadg,
                  char          *textarray[],
                  int           textpen)
{
   int i;
   struct STS_Cycle  *cycle_info;
   
   MakeGadgText(gadg, textarray[0], textpen);
   gadg->GadgetText->LeftEdge += 10;
   gadg->GadgetText->TopEdge   = 3;

   cycle_info = (struct STS_Cycle *) malloc(sizeof(struct STS_Cycle));
   if(cycle_info==NULL) Die("MakeCycleText(): Unable to allocate memory.");

   gadg->UserData       = (APTR)cycle_info;
   cycle_info->text     = textarray;
   cycle_info->current  = 0;
   for(i=0; textarray[i]; i++) ;
   cycle_info->ntext    = i;
   
   return(0);
}

