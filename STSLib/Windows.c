/***************************************************************************

   Program:    STSLib
   File:       Windows.c
   
   Version:    V1.3
   Date:       19.11.91
   Function:   Routines to build windows and display window-based requesters
   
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
/* This is used for creating a dummy true requester when displaying
   window-based requesters
*/
static struct Requester STSDummyReq;

/**************************************************************************/
/*>struct NewWindow *BuildWindow(struct Screen  *scrn, int left,
                                 int top, int width, int height,
                                 char *title, int sizing, int closegadget)
   -----------------------------------------------------------------------
   Input:   struct Screen     *scrn       Screen on which to place window
                                          If NULL, will go to Workbench
            int               left        X-position of window
            int               top         Y-position of window
            int               width       Width of window
            int               height      Height of window
            char              *title      Title for window
            int               sizing      0: No sizing gadgets
                                          1: Sizing gadgets
            int               closegadget 0: No close gadgets
                                          1: Close gadgets
   Returns: struct NewWindow *            New window structure

   Allocates memory and fills in a NewWindow structure. If the screen is
   specified as NULL, the window will appear on the Workbench.
   
   18.06.93 Added casts to USHORT on -1's
*/
struct NewWindow *BuildWindow(struct Screen  *scrn,
                              int            left,
                              int            top,
                              int            width,
                              int            height,
                              char           *title,
                              int            sizing,
                              int            closegadget)
{
   struct NewWindow *nw;
   nw = (struct NewWindow *)malloc(sizeof(struct NewWindow));
   if(nw==NULL) Die("BuildWindow(): Unable to allocate memory.");

   nw->LeftEdge    = left;
   nw->TopEdge     = top;
   nw->Width       = nw->MinWidth   = width;
   nw->Height      = nw->MinHeight  = height;
   nw->DetailPen   = 0;
   nw->BlockPen    = 1;
   nw->IDCMPFlags  = IDCMP_GADGETUP;
   nw->Flags       = WFLG_DRAGBAR | WFLG_DEPTHGADGET | WFLG_ACTIVATE | 
                     WFLG_SMART_REFRESH | WFLG_NOCAREREFRESH;
   nw->FirstGadget = NULL;
   nw->CheckMark   = NULL;
   nw->Title       = title;
   nw->BitMap      = NULL;
   nw->MaxWidth    = (USHORT)-1;
   nw->MaxHeight   = (USHORT)-1;
   if(scrn!=NULL)
   {
      nw->Screen      = scrn;
      nw->Type        = CUSTOMSCREEN;
   }
   else
   {
      nw->Screen      = NULL;
      nw->Type        = WBENCHSCREEN;
   }
   
   if(sizing)        nw->Flags |= WFLG_SIZEGADGET;
   if(closegadget)
   {
      nw->Flags      |= WFLG_CLOSEGADGET;
      nw->IDCMPFlags |= IDCMP_CLOSEWINDOW;
   }

   return(nw);
}

/**************************************************************************/
/*>SelectPens(struct Screen *scrn, int *tlpen, int *brpen)
   -------------------------------------------------------
   Input:   struct Screen  *scrn          Screen for which pens to be found
   Output:  int            *tlpen         The top left pen
            int            *brpen         The bottom right pen
            
   Given a screen pointer (or NULL, in which case uses the Workbench),
   calculates the `best' pair of pens to use for the 3D look. The darkest
   available pen is selected for the bottom right. If a pen of the same
   colour bias is available which is bright enough, this is selected for
   top left; otherwise, the brightest pen is selected.
*/
int SelectPens(struct Screen   *scrn,
               int             *tlpen,
               int             *brpen)
{
   USHORT R,G,B;              /* Used for RGB colour levels          */
   UWORD  colour;             /* Packed RGB colour value             */
   USHORT bright[2],          /* Brightness of pens (0:br, 1:tl)     */
          backbright;         /* Background brightness               */
   struct ViewPort *VPort;    /* A screen viewport                   */
   struct Screen   WBscrn;    /* The Workbench screen                */
   int    maxcol,             /* Number of colours in a screen       */
          j, k,               /* General counters                    */
          RGB1, RGB2;         /* Which is brightest: 1=R,2=G,3=B     */
   int    MadeChange = FALSE; /* Flag to indicate pens changed       */
   
   /* Set default pens */
   *brpen = 1; /* Bottom Right   */
   *tlpen = 2; /* Top left       */
   
   /* Initialise brightness of pens.   */
   bright[0] = 100;
   bright[1] = 0;
   
   /* Get the viewport and max. number of colours */
   if(scrn!=NULL)
   {
      VPort = &(scrn->ViewPort);
      maxcol = 1 << scrn->RastPort.BitMap->Depth;
   }
   else
   {
      /* We're using the Workbench, so get the WB screen info */
      GetScreenData(&WBscrn,sizeof(struct Screen), WBENCHSCREEN, NULL);
      
      VPort = &(WBscrn.ViewPort);
      maxcol = 1 << WBscrn.RastPort.BitMap->Depth;
   }
   
   /*** Find the brightness of the background ***/
   colour = GetRGB4(VPort->ColorMap,0);
   R      = (USHORT)((colour >> 8) & 0xF);
   G      = (USHORT)((colour >> 4) & 0xF);
   B      = (USHORT)((colour >> 0) & 0xF);

   backbright = R + G + B;
   
   /*** Find which pen is darkest and at least 9 different 
        from background.
   ***/
   for(j=1; j<maxcol; j++)
   { 
      colour = GetRGB4(VPort->ColorMap,j);
      R      = (USHORT)((colour >> 8) & 0xF);
      G      = (USHORT)((colour >> 4) & 0xF);
      B      = (USHORT)((colour >> 0) & 0xF);
      
      if((abs(R + G + B - backbright) >= 9) && (R + G + B) < bright[0])
      {
         /* This is a darker pen */
         bright[0] = R + G + B;
         *brpen    = j;
      }
   }
   
   /* If pen2 (the defualt bright pen) has been found to be the darkest,
      reset the default bright pen to pen1
   */
   if(*tlpen == *brpen) *tlpen = 1;


   /*** Find the colour bias of the darkest pen ***/
   colour = GetRGB4(VPort->ColorMap,*brpen);
   R      = (USHORT)((colour >> 8) & 0xF);
   G      = (USHORT)((colour >> 4) & 0xF);
   B      = (USHORT)((colour >> 0) & 0xF);

   if     (R>G+3 && R>B+3)      RGB1 = 1;          /* Red-ish     */
   else if(G>R+3 && G>B+3)      RGB1 = 2;          /* Green-ish   */
   else if(B>R+3 && B>G+3)      RGB1 = 4;          /* Blue-ish    */
   else if(abs(R-G)<4 && R>B+3) RGB1 = 3;          /* Yellow-ish  */
   else if(abs(R-B)<4 && R>G+3) RGB1 = 5;          /* Purple-ish  */
   else if(abs(G-B)<4 && G>R+3) RGB1 = 6;          /* Cyan-ish    */
   else RGB1 = 7;                                  /* Grey-ish    */
      

   /***  For each pen, see if it has the same colour bias as the darkest pen
         and is at least 4 brighter. If so, and it is brighter that the
         current brightest pen, update.
   ***/
   for(k=1; k<maxcol; k++)
   {
      /* If it isn't the darkest pen */
      if(k != *brpen)
      {
         colour = GetRGB4(VPort->ColorMap,k);
         R      = (USHORT)((colour >> 8) & 0xF);
         G      = (USHORT)((colour >> 4) & 0xF);
         B      = (USHORT)((colour >> 0) & 0xF);
         
         if     (R>G+3 && R>B+3)      RGB2 = 1;    /* Red-ish     */
         else if(G>R+3 && G>B+3)      RGB2 = 2;    /* Green-ish   */
         else if(B>R+3 && B>G+3)      RGB2 = 4;    /* Blue-ish    */
         else if(abs(R-G)<4 && R>B+3) RGB2 = 3;    /* Yellow-ish  */
         else if(abs(R-B)<4 && R>G+3) RGB2 = 5;    /* Purple-ish  */
         else if(abs(G-B)<4 && G>R+3) RGB2 = 6;    /* Cyan-ish    */
         else RGB2 = 7;                            /* Grey-ish    */
      
         /* If the pen:
            1. has the same colour bias as the dark pen (RGB1 vs. RGB2),
            2. is brighter than the current bright pen, 
            3. has one RGB component of at least 11
            update the pen to be used.
         */
         if(RGB1 == RGB2)
         {
            int brightness;
            
            brightness = R + G + B;
            
            if((brightness-bright[0] > 4) && 
               (brightness > bright[1])   &&
               (R >= 11) || (G >= 11) || (B >= 11))
            {
               bright[1]   = brightness;
               *tlpen      = k;
               MadeChange  = TRUE;
            }
         }
      }
   }

   /***  If we didn't find a bright pen with the same colour balance as the
         darkest pen, simply choose the brightest.
   ***/
   if(!MadeChange)
   {
      bright[1] = 0;
      
      for(j=1; j<maxcol; j++)
      {
         colour = GetRGB4(VPort->ColorMap,j);
         R      = (USHORT)((colour >> 8) & 0xF);
         G      = (USHORT)((colour >> 4) & 0xF);
         B      = (USHORT)((colour >> 0) & 0xF);
      
         if((R + G + B) >= bright[1])
         {
            /* This is a lighter pen. */
            bright[1] = R + G + B;
            *tlpen    = j;
         }
      }
   }
   
   return(0);
}
/**************************************************************************/
/*>struct Window *DisplayWindowReq(struct NewWindow *Reqnw,
                                   struct Window *wind)
   --------------------------------------------------------
   Input:   struct NewWindow  *Reqnw   NewWindow structure for window-based
                                       requester
            struct Window     *wind    Parent window for requester.
   Returns: struct Window *            Pointer to created window.
   
   Displays a window to be used as a requester. A dummy true requester is also
   attached to the parent window to lock its gadgets and menus. 

   04.02.92 V1.02 Original
   12.03.92 V1.04 Changed to lock parent window
*/
struct Window *DisplayWindowReq(struct NewWindow *Reqnw,
                                struct Window *wind)
{
   static int STSReqDone = 0;

   /* Initialise dummy requester, if not yet done */
   if(!STSReqDone)
   {
      InitRequester(&STSDummyReq);
      STSReqDone = 1;
   }
   
   if(!wind->FirstRequest) Request(&STSDummyReq, wind);
   
   /* Do our window requester */
   return((struct Window *)OpenWindow(Reqnw));
}
/***************************************************************************/
/*>RemoveWindowReq(struct Window *reqwind, struct Window *parent)
   --------------------------------------------------------------
   Input:   struct Window     *reqwind Pointer to a window-based requester.
            struct Window     *parent  Pointer to parent window.
   
   Removes a window-based requester. The parent window locked by the call to 
   DisplayWindowReq() will be unlocked by removing the dummy true requester.

   04.02.92 V1.02 Original
   12.03.92 V1.04 Changed to unlock parent window. Now has second parameter.
*/
int RemoveWindowReq(struct Window *reqwind,
                    struct Window *parent)
{
   /* Close the `requester' window */
   CloseWindow(reqwind);

   /* Get rid of the dummy requester */
   EndRequest(&STSDummyReq, parent);
   
   return(0);
}
