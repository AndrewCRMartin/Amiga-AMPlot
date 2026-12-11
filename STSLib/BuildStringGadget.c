/***************************************************************************

   Program:    STSLib
   File:       BuildStringGadget.c
   
   Version:    V1.2
   Date:       19.11.91
   Function:   Build a string gadget & support routines
   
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

static UBYTE STS_UndoBuffer[STS_MAXUNDO];

/**************************************************************************/
/*>struct Gadget *BuildStringGadget(struct NewWindow *nw, char *textbuffer,
                                    int nchar, int left, int top,
                                    int size, int tlpen, int brpen,
                                    int justification, int int_gadg)
   ------------------------------------------------------------------------
   I/O:     struct NewWindow  *nw            Pointer to new window structure
                                             to which gadget is to be joined
   Input:   char              *textbuffer    Text buffer in which gadget
                                             text will be stored.
            int               nchar          Size of buffer.
            int               left           X-position of gadget
            int               top            Y-position of gadget
            int               size           Character width of gadget
            int               tlpen          Top left pen      (0: standard)
            int               brpen          Bottom right pen  (0: standard)
            int               justification  Text justification(0: left)
                                                               (1: right)
                                                               (2: centre)
            int               int_gadg       Gadget type       (0: string)
                                                               (1: integer)

   Builds a string gadget. Any initial string should be in textbuffer and
   the returned string will be found there.
   The total dimensions of the gadget will be:
      Width  = size*8 + 11
      Height = 14
*/
struct Gadget *BuildStringGadget(struct NewWindow *nw,
                                 char             *textbuffer,
                                 int              nchar,
                                 int              left,
                                 int              top,
                                 int              size,
                                 int              tlpen,
                                 int              brpen,
                                 int              justification,
                                 int              int_gadg)
{
   struct Gadget     *gadg,
                     *p;
   int               rel_right   = 0,
                     rel_bottom  = 0,
                     xsize,
                     ysize;

   /* Convert size in characters to pixels */
   xsize = 8 * size;
   ysize = 8;

   /* Calculate Pens */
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

   /* Calculate Position */
   switch(left)
   {
   case 0:                             /* Centre                  */
      left = nw->Width/2 - xsize/2;
      break;
   case -1:                            /* Standard left position  */
      left = 17;
      break;
   case -2:                            /* Standard right position */
      rel_right = 1;
      if((nw->Flags & WFLG_SIZEGADGET) && !(nw->Flags & WFLG_SIZEBBOTTOM))
         left = -(xsize + 34);
      else
         left = -(xsize + 18);
      break;
   default:
      left += 6;
      break;
   }
   
   switch(top)
   {
   case -1:                            /* Standard bottom         */
      rel_bottom = 1;
      if((nw->Flags & WFLG_SIZEGADGET) && (nw->Flags & WFLG_SIZEBBOTTOM))
         top = -(ysize + 18);
      else
         top = -(ysize + 10);
      break;
   default:
      top += 3;
      break;
   }
   
   /* Check gadget will fit in the window */
   if(left + xsize > nw->Width || top + ysize > nw->Height)
      Die("BuildStringGadget(): Needs larger window!");
      
   /* Allocate memory for Gadget Structure */
   gadg = (struct Gadget *)malloc(sizeof(struct Gadget));
   if(gadg==NULL) Die("BuildStringGadget(): Unable to allocate gadget memory.");
   
   /* Link the new gadget into the NewWindow structure */
   if(nw->FirstGadget==NULL)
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
   gadg->GadgetType     = GTYP_STRGADGET;
   gadg->SelectRender   = NULL;
   gadg->MutualExclude  = NULL;
   gadg->Activation     = GACT_RELVERIFY;
   gadg->UserData       = NULL;
   gadg->Flags          = NULL;
   gadg->GadgetText     = NULL;
   
   /* Identify this as one of our gadgets */
   gadg->GadgetID       = STS_GADGET;

   /* If gadget is relative to right, or bottom, correct flags */
   if(rel_bottom)       gadg->Flags |= GFLG_RELBOTTOM;
   if(rel_right)        gadg->Flags |= GFLG_RELRIGHT;
   
   /* Set Activation flag based on justification */
   switch(justification)
   {
   case 0:
      gadg->Activation |= GACT_STRINGLEFT;
      break;
   case 1:
      gadg->Activation |= GACT_STRINGRIGHT;
      break;
   case 2:
      gadg->Activation |= GACT_STRINGCENTER;
      break;
   }
   
   /* If it's an integer gadget, set the flag */
   if(int_gadg) gadg->Activation |= GACT_LONGINT;

   /* Fill in borders */
   MakeGadgDBorder(gadg,tlpen,brpen);
   
   /* Fill in special info */
   MakeStringInfo(gadg,textbuffer,nchar);
   
   return(gadg);
}

/**************************************************************************/
/*>MakeGadgDBorder(struct Gadget *gadg, int tlpen, int brpen)
   ----------------------------------------------------------
   I/O:     struct Gadget  *gadg          Gadget to which border is to be
                                          linked
   Input:   int            tlpen          Top-left pen
            int            brpen          Bottom-right pen
            
   Creates a 3D double border for a string type gadget. The pens must be
   specfied correctly. This is called by BuildStringGadget().
*/
int MakeGadgDBorder(struct Gadget *gadg,
                    int           tlpen,
                    int           brpen)
{
   struct Border  *bord1,
                  *bord2,
                  *bord3,
                  *bord4;
   int            xsize,
                  ysize;
                  
   xsize = gadg->Width + 3;
   ysize = gadg->Height + 2;
   
   /* Allocate memory for borders */
   bord1 = gadg->GadgetRender = (APTR)malloc(sizeof(struct Border));
   if(bord1==NULL) Die("MakeGadgDBorder(): Unable to allocate memory.");
   bord2 = bord1->NextBorder = (struct Border *)
                                  malloc(sizeof(struct Border));
   if(bord2==NULL) Die("MakeGadgDBorder(): Unable to allocate memory");
   bord3 = bord2->NextBorder = (struct Border *)
                                  malloc(sizeof(struct Border));
   if(bord3==NULL) Die("MakeGadgDBorder(): Unable to allocate memory.");
   bord4 = bord3->NextBorder = (struct Border *)
                                  malloc(sizeof(struct Border));
   if(bord4==NULL) Die("MakeGadgDBorder(): Unable to allocate memory.");
   bord4->NextBorder = NULL;
   
   /* Fill in Border structures */
   bord1->LeftEdge = bord2->LeftEdge = 
                     bord3->LeftEdge = bord4->LeftEdge = -2;
   bord1->TopEdge  = bord2->TopEdge  = 
                     bord3->TopEdge  = bord4->TopEdge  = -2;
   bord1->FrontPen = bord4->FrontPen = tlpen;
   bord2->FrontPen = bord3->FrontPen = brpen;
   bord1->DrawMode = bord2->DrawMode = 
                     bord3->DrawMode = bord4->DrawMode = JAM1;
   bord1->Count    = bord2->Count    = 
                     bord3->Count    = bord4->Count    = 5;
   bord1->XY = (SHORT *)malloc(10*sizeof(SHORT));
   bord2->XY = (SHORT *)malloc(10*sizeof(SHORT));
   bord3->XY = (SHORT *)malloc(10*sizeof(SHORT));
   bord4->XY = (SHORT *)malloc(10*sizeof(SHORT));
   if(bord1->XY == NULL || bord2->XY == NULL || 
      bord3->XY == NULL || bord4->XY == NULL)
      Die("MakeGadgDBorder(): Unable to allocate memory.");
   xsize++;
   ysize++;
   
   /* Set up the border vectors */
   bord1->XY[0] = 0;
   bord1->XY[1] = ysize;
   bord1->XY[2] = xsize;
   bord1->XY[3] = ysize;
   bord1->XY[4] = xsize;
   bord1->XY[5] = 1;
   bord1->XY[6] = xsize+1;
   bord1->XY[7] = 0;
   bord1->XY[8] = xsize+1;
   bord1->XY[9] = ysize;

   bord2->XY[0] = xsize;
   bord2->XY[1] = 0;
   bord2->XY[2] = 0;
   bord2->XY[3] = 0;
   bord2->XY[4] = 0;
   bord2->XY[5] = ysize-1;
   bord2->XY[6] = -1;
   bord2->XY[7] = ysize;
   bord2->XY[8] = -1;
   bord2->XY[9] = 0;

   bord3->XY[0] = -2;
   bord3->XY[1] = ysize+1;
   bord3->XY[2] = xsize+2;
   bord3->XY[3] = ysize+1;
   bord3->XY[4] = xsize+2;
   bord3->XY[5] = 0;
   bord3->XY[6] = xsize+3;
   bord3->XY[7] = -1;
   bord3->XY[8] = xsize+3;
   bord3->XY[9] = ysize+1;

   bord4->XY[0] = xsize+2;
   bord4->XY[1] = -1;
   bord4->XY[2] = -2;
   bord4->XY[3] = -1;
   bord4->XY[4] = -2;
   bord4->XY[5] = ysize;
   bord4->XY[6] = -3;
   bord4->XY[7] = ysize+1;
   bord4->XY[8] = -3;
   bord4->XY[9] = -1;
   
   return(0);
}

/**************************************************************************/
/*>MakeStringInfo(struct Gadget *gadg, char *textbuffer, int nchar)
   ----------------------------------------------------------------
   I/O:     struct Gadget  *gadg          Gadget for which string info must
                                          be created.
   Input:   char           *textbuffer    Text buffer in which gadget text
                                          will be stored.
            int            nchar          Size of buffer.
            
   Creates the StringInfo structure for a string gadget and links it to the
   gadget. This is called by BuildStringGadget().
*/
int MakeStringInfo(struct Gadget *gadg,
                    char          *textbuffer,
                    int           nchar)
{
   struct StringInfo *SInfo;
   
   SInfo = (struct StringInfo *)malloc(sizeof(struct StringInfo));
   if(SInfo==NULL) Die("MakeStringInfo(): Unable to allocate memory.");
   
   /* Link special info into gadget */
   gadg->SpecialInfo = SInfo;
   
   /* Set up special info data */
   SInfo->Buffer     = (UBYTE *)textbuffer;
   SInfo->UndoBuffer = STS_UndoBuffer;
   SInfo->MaxChars   = nchar;
   SInfo->BufferPos  = 0;
   SInfo->DispPos    = 0;
   SInfo->LongInt    = 0;
   
   return(0);
}

