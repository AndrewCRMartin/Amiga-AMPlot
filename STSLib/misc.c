/***************************************************************************

   Program:    STSLib
   File:       Misc.c 
   
   Version:    V1.2
   Date:       19.11.91
   Function:   Misc routines. STS_MAIN is defined to define externs.
   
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
#define STS_MAIN 1

/**************************************************************************/
#include "sts_include.h"

/**************************************************************************/

   
static SHORT STS_DRAW_VECTORS1[] = {
   0,0,
   0,0,
   0,0,
   0,0,
   0,0
};

static SHORT STS_DRAW_VECTORS2[] = {
   0,0,
   0,0,
   0,0,
   0,0,
   0,0
};

static struct Border STS_DRAW_BORDER2 = {
   0,0,
   1,0,JAM1,
   5,
   STS_DRAW_VECTORS2,
   NULL
};

static struct Border STS_DRAW_BORDER1 = {
   0,0,
   2,0,JAM1,
   5,
   STS_DRAW_VECTORS1,
   &STS_DRAW_BORDER2
};



/**************************************************************************/
/*>struct Gadget *WaitForEndGadget(struct Window *Wind)
   ----------------------------------------------------
   Input:   struct Window  *Wind          Window in which we are to wait.
   Returns: struct Gadget  *              Pointer to gadget clicked.

   Waits for the user to click on a gadget with the GACT_ENDGADGET
   Activation flag set. This flag is normally set for use with Intuition
   requesters, but has been co-opted for use with STS requester-style
   windows.
*/
struct Gadget *WaitForEndGadget(struct Window *Wind)
{
   struct IntuiMessage  *message;
   ULONG                Signals;
   ULONG                MIClass;
   struct Gadget        *gadget;

   /* Wait till the user has clicked on a gadget with the GACT_ENDGADGET
      flag set
   */
   do
   {
      Signals = Wait(1<<Wind->UserPort->mp_SigBit);
      while((message=(struct IntuiMessage *)GetMsg(Wind->UserPort))!=NULL)
      {
         gadget = NULL;
         if((MIClass = message->Class) == IDCMP_GADGETUP)
            gadget = (struct Gadget *)message->IAddress;

         ReplyMsg((struct Message *)message);
         if(gadget != NULL) HandleSTSGadget(Wind, gadget);
      }
   } while (gadget==NULL || !(gadget->Activation & GACT_ENDGADGET));

   return(gadget);
}

/**************************************************************************/
/*>MakeEndGadget(struct Gadget *gadg)
   ----------------------------------
   I/O:     struct Gadget     *gadg    Pointer to gadget to fix.

   Modifies the Activation flags of a gadget to set the GACT_ENDGADGET flag.
   The endgadget flag should be set for CANCEL, OK and the like in gadgets 
   which are to be used in STS requester-like windows. WaitForEndGadget()
   will wait until a gadget with this flag set is clicked.
*/
int MakeEndGadget(struct Gadget *gadg)
{
   gadg->Activation |= GACT_ENDGADGET;
   
   return(0);
}

/**************************************************************************/
/*>DrawFrame(struct RastPort *rp, int left, int top, int width, int height,
             int tlpen, int brpen, int depress)
   ------------------------------------------------------------------------
   Input:   struct RastPort   *rp      Pointer to RastPort
            int               left     Left X-coordinate
            int               top      Top Y-coordinate
            int               width    Width
            int               height   Height
            int               tlpen    Top left pen     (0: standard)
            int               brpen    Bottom right pen (0: standard)
            int               depress  0: Raised, 1: Depressed.
            
   Draws a raised or depressed frame into a rastport.
*/
int DrawFrame(struct RastPort *rp,
              int             left,
              int             top,
              int             width,
              int             height,
              int             tlpen,
              int             brpen,
              int             depress)
{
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

   if(depress)
   {
      STS_DRAW_BORDER1.FrontPen = brpen;
      STS_DRAW_BORDER2.FrontPen = tlpen;
   }
   else
   {
      STS_DRAW_BORDER1.FrontPen = tlpen;
      STS_DRAW_BORDER2.FrontPen = brpen;
   }

   STS_DRAW_VECTORS1[0] = width;
   STS_DRAW_VECTORS1[1] = 0;
   STS_DRAW_VECTORS1[2] = 0;
   STS_DRAW_VECTORS1[3] = 0;
   STS_DRAW_VECTORS1[4] = 0;
   STS_DRAW_VECTORS1[5] = height-1;
   STS_DRAW_VECTORS1[6] = -1;
   STS_DRAW_VECTORS1[7] = height;
   STS_DRAW_VECTORS1[8] = -1;
   STS_DRAW_VECTORS1[9] = 0;
   
   STS_DRAW_VECTORS2[0] = 0;
   STS_DRAW_VECTORS2[1] = height;
   STS_DRAW_VECTORS2[2] = width;
   STS_DRAW_VECTORS2[3] = height;
   STS_DRAW_VECTORS2[4] = width;
   STS_DRAW_VECTORS2[5] = 1;
   STS_DRAW_VECTORS2[6] = width+1;
   STS_DRAW_VECTORS2[7] = 0;
   STS_DRAW_VECTORS2[8] = width+1;
   STS_DRAW_VECTORS2[9] = height;

   DrawBorder(rp,&STS_DRAW_BORDER1,left,top);

   return(0);
}

/***************************************************************************/
/*>BuildFrame(struct NewWindow *nw, int left, int top, int width, int height,
             int tlpen, int brpen, int depressed)
   --------------------------------------------------------------------------
   Input:   struct NewWindow  *nw      Pointer to NewWindow structure into
                                       which border will be linked.
            int               left     Left X-coordinate
            int               top      Top Y-coordinate
            int               width    Width
            int               height   Height
            int               tlpen    Top left pen     (0: standard)
            int               brpen    Bottom right pen (0: standard)
            int               depress  0: Raised, 1: Depressed.
            
   Creates a raised or depressed frame by attaching it to a dummy gadget in
   the NewWindow gadget list. Only creates a dummy gadget if one does not
   already exist.
*/
int BuildFrame(struct NewWindow *nw,
              int             left,
              int             top,
              int             width,
              int             height,
              int             tlpen,
              int             brpen,
              int             depressed)
{
   struct Gadget *gadg,
                 *p;
   struct Border *bord1,
                 *bord2,
                 *q;
   int           xsize,
                 ysize;
   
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
   
   /* Create the border */
   xsize = width - 2;
   ysize = height;

   /* Allocate space for borders */
   bord1 = (APTR)malloc(sizeof(struct Border));
   if(bord1==NULL) Die("MakeGadgBorder(): Unable to allocate memory");
   bord1->NextBorder = bord2 = (struct Border *)malloc(sizeof(struct Border));
   if(bord2==NULL) Die("MakeGadgBorder(): Unable to allocate memory");
   bord2->NextBorder = NULL;
   
   if(gadg->GadgetRender != NULL)
   {
      for(q=gadg->GadgetRender; q->NextBorder != NULL; q=q->NextBorder) ;
      q->NextBorder = bord1;
   }
   else
   {
      gadg->GadgetRender = bord1;
   }
   
   /* Fill in Border structure */
   bord1->LeftEdge   = bord2->LeftEdge = left;
   bord1->TopEdge    = bord2->TopEdge  = top;
   bord1->BackPen    = bord2->BackPen  = 0;
   bord1->DrawMode   = bord2->DrawMode = JAM1;
   bord1->Count      = bord2->Count    = 5;
   bord1->XY = (SHORT *)malloc(10*sizeof(SHORT));
   bord2->XY = (SHORT *)malloc(10*sizeof(SHORT));
   if(bord1->XY == NULL || bord2->XY == NULL)
      Die("MakeGadgBorder(): Unable to allocate memory");

   if(depressed)
   {
      bord1->FrontPen   = brpen;
      bord2->FrontPen   = tlpen;
   }
   else
   {
      bord1->FrontPen   = tlpen;
      bord2->FrontPen   = brpen;
   }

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

/***************************************************************************/
/*>int STSAutoRequest(struct Window *wind, struct IntuiText *itext,
                      struct IntuiText *oktext, struct IntuiText *canceltext,
                      ULONG posflags, ULONG negflags, int xsize, int ysize)
   --------------------------------------------------------------------------
   Input:   struct Window     *wind    Window with which requester is
                                       associated
            struct IntuiText  *itext   Text to display in requester
            struct IntuiText  *oktext  Text for OK gadget 
            struct IntuiText  *cantext Text for CANCEL gadget
            ULONG             posflags IDCMP flags to satisfy as OK
            ULONG             negflags IDCMP flags to satisfy as CANCEL
            int               xsize    X size of requester (ignored)
            int               ysize    Y size of requester (ignored)
   Returns: int

   AutoRequest() looks fine under V2.0, but looks awful under V1.3 on a 
   custom screen. Under V2.0, this routine calls AutoRequest(); under
   V1.3 will display a window based pretty version.
   It is used identically to AutoRequest() though under V1.3, only the first
   IntuiText structure in the oktext and cantext linked lists will be used.
   As in V2.0, the dimensions and IntuiText dimensions and spacing are ignored.
   
   Should do an alert if unable to get memory. Doesn't do so yet.
*/
int STSAutoRequest(struct Window    *wind,
                   struct IntuiText *itext,
                   struct IntuiText *oktext,
                   struct IntuiText *canceltext,
                   ULONG            posflags,
                   ULONG            negflags,
                   int              xsize,
                   int              ysize)
{
   struct NewWindow  ReqNewWindow;
   struct Window     *ReqWindow;
   struct Screen     WBscrn;
   struct IntuiText  *p;
   struct TextAttr   *font;
   struct Gadget     *GadgetOK,
                     *GadgetCANCEL;

   /* Variables for IDCMP handling */
   struct   IntuiMessage *message;
   ULONG    Signals;
   ULONG    MIClass;
   USHORT   MICode;
   APTR     MIAddress;
   
   int      ntext,
            maxheight,
            screenbar = 10,
            fontheight = 8,
            textypos,
            tlpen,
            brpen;

#ifdef V2AUTOREQ
   if(IntuitionBase->LibNode.lib_Version >= 36)
   {
/*** We can use V2.0 AutoRequest() ***/
      return((int)AutoRequest(wind,itext,oktext,canceltext,posflags,negflags,xsize,ysize));
   }
   else
   {
#endif
/*** Build our own AutoRequest() for V1.3 ***/
      /* We ignore the supplied values of xsize and ysize and calculate our own */
      xsize     = 0;
      ysize     = 0;
      ntext     = 0;
      maxheight = 0;
      
/*** Get default fontheight and screen bar height from screen ***/
      if(wind != NULL)
      {
         font       = wind->WScreen->Font;
         fontheight = font->ta_YSize;
         screenbar  = wind->WScreen->WBorTop + fontheight + 1;
         SelectPens(wind->WScreen, &tlpen, &brpen);
      }
      else
      {
         /* Get data from Workbench */
         GetScreenData(&WBscrn,sizeof(struct Screen), WBENCHSCREEN, NULL);
         font       = WBscrn.Font;
         fontheight = font->ta_YSize;
         screenbar  = WBscrn.WBorTop + fontheight + 1;
         SelectPens(&WBscrn, &tlpen, &brpen);
      }
      
/*** Step through the IntuiText linked list, changing fonts & pens ***/
      for(p=itext; p!=NULL; p=p->NextText)
      {
         int length,
             height;
             
         ntext++; /* Count the number of text items */
         
         /* Reset the pen and font if not specified */
         p->FrontPen = 1;     
         if(p->ITextFont == NULL) p->ITextFont = font;

         /* Find the maximum length string */
         length = IntuiTextLength(p);
         if(length > xsize) xsize = length;
         
         /* Find the maximum height string */
         if(p->ITextFont != NULL)
            height = p->ITextFont->ta_YSize;
         else
            height = fontheight;

         if(height > maxheight) maxheight = height;
      }
      
      /* Calculate the window size from the max. width and height */
      maxheight += 2;
      xsize += 120;
      ysize = ((ntext+1) * maxheight + screenbar + 70);

/*** Respace the text along X and Y ***/
      /* Centre all the IntuiText's along X */
      for(p=itext; p!=NULL; p=p->NextText)
      {
         int length;
         
         length = IntuiTextLength(p);
         p->LeftEdge = (xsize-length)/2;
      }

      /* Find the Y middle of the frame */
      textypos = screenbar + 10 + (ysize-(screenbar+40))/2;
      /* Move up to fit all the text */
      textypos -= (maxheight*ntext)/2;
      /* Change the Y position */
      for(p=itext; p != NULL; p=p->NextText)
      {
         p->TopEdge   = textypos;
         textypos    += maxheight;
      }
      
/*** Create the NewWindow structure ***/
      ReqNewWindow.LeftEdge      = 0;
      ReqNewWindow.TopEdge       = 0;
      ReqNewWindow.Width         = xsize;
      ReqNewWindow.Height        = ysize;
      ReqNewWindow.DetailPen     = 0;
      ReqNewWindow.BlockPen      = 1;
      ReqNewWindow.IDCMPFlags    = IDCMP_GADGETUP | posflags | negflags;
      ReqNewWindow.Flags         = WFLG_DRAGBAR|WFLG_DEPTHGADGET|
                                   WFLG_ACTIVATE|WFLG_NOCAREREFRESH;
      ReqNewWindow.FirstGadget   = NULL;
      ReqNewWindow.CheckMark     = NULL;
      if(wind != NULL)
      {
         ReqNewWindow.Title      = wind->Title;
         ReqNewWindow.Screen     = wind->WScreen;
      }
      else
      {
         ReqNewWindow.Title      = NULL;
         ReqNewWindow.Screen     = NULL;
      }
      ReqNewWindow.BitMap        = NULL;
      ReqNewWindow.MinWidth      = xsize;
      ReqNewWindow.MinHeight     = ysize;
      ReqNewWindow.MaxWidth      = xsize;
      ReqNewWindow.MaxHeight     = ysize;

      if(wind != NULL)
         ReqNewWindow.Type       = CUSTOMSCREEN;
      else
         ReqNewWindow.Type       = WBENCHSCREEN;


/*** Build the gadgets ***/
      /* Build OK gadget */
      GadgetOK     = BuildBoolGadget(&ReqNewWindow,oktext->IText,
                                     -1,-1,
                                     strlen(oktext->IText), 1,
                                     1, tlpen, brpen, 0, 0);
      /* Build CANCEL gadget */
      GadgetCANCEL = BuildBoolGadget(&ReqNewWindow, canceltext->IText,
                                     -2, -1,
                                     strlen(canceltext->IText), 1,
                                     1, tlpen, brpen, 0, 0);

/*** Open the window and wait for IDCMP ***/
      if((GadgetOK != NULL) &&
         (GadgetCANCEL != NULL) &&
         ((ReqWindow = (struct Window *)OpenWindow(&ReqNewWindow)) != NULL))
      {
         /* Display the text */
         PrintIText(ReqWindow->RPort, itext, 0, 0);

         /* Draw internal border */
         DrawFrame(ReqWindow->RPort, 13, ReqWindow->BorderTop+10, 
                   xsize-28, ysize-(screenbar+40), tlpen, brpen, 1);
                   
         /* Make sure the screen containing the window is at the front */
         if(wind != NULL)
            ScreenToFront(wind->WScreen);
         else
            WBenchToFront();
         
         /* Wait for messages from window */
         Signals = Wait(1<<ReqWindow->UserPort->mp_SigBit);

         /* Handle messages from the window */
         while ((message = (struct IntuiMessage *)
            GetMsg(ReqWindow->UserPort))!=NULL)
         {
            MIClass   = message->Class;
            MICode    = message->Code;
            MIAddress = message->IAddress;
   
            ReplyMsg((struct Message *)message);
   
            if(MIClass == IDCMP_GADGETUP)
            {
               if(MIAddress == (APTR)GadgetOK)
               {
                  CloseWindow(ReqWindow);
                  FreeSTSGadgets(GadgetOK);
                  return(1);
               }
               else
               {
                  CloseWindow(ReqWindow);
                  FreeSTSGadgets(GadgetOK);
                  return(0);
               }
            }
            else if(MIClass & posflags)
            {
               CloseWindow(ReqWindow);
               FreeSTSGadgets(GadgetOK);
               return(1);
            }
            else if(MIClass & negflags)
            {
               CloseWindow(ReqWindow);
               FreeSTSGadgets(GadgetOK);
               return(0);
            }
         }
      }
      else
      {
         /* We weren't able to create one of the gadgets or open the window 
            so we should do an alert... Not yet implemented.
         */
         FreeSTSGadgets(GadgetOK);
      }
#ifdef V2AUTOREQ
   }
#endif
   return(0);
}


/**************************************************************************/
/*>ReqMessage(struct Window *wind, char *string, int flag)
   -------------------------------------------------------
   Input:   struct Window     *wind    Window in which to issue message
            char              *string  String for message
            int               flag     0: OK/OK    1: OK/CANCEL
   Returns: int                        0: CANCEL clicked, 1: OK clicked

   Displays a message in an AutoRequester and waits for the user to click 
   a gadget. Returns a value depending on the gadget clicked.
*/
int ReqMessage(struct Window *wind,
               char          *string,
               int           flag)
{
   struct IntuiText  *IText,
                     *OK,
                     *CANCEL;
   int               clen,
                     plen,
                     retval=0;
   

   /* Create the IntuiText, but use the default font instead of Topaz80 */
   IText  = MakeText(NULL,string,1,30,25,0);
   if(IText!=NULL) IText->ITextFont = NULL;
   
   OK     = MakeText(NULL,"OK",1,AUTOLEFTEDGE,AUTOTOPEDGE,0);
   CANCEL = MakeText(NULL,"CANCEL",1,AUTOLEFTEDGE,AUTOTOPEDGE,0);

   clen = strlen(string);
   plen = clen * 8;
   
   if(IText != NULL && OK != NULL && CANCEL != NULL)
   {
      if(flag)
         retval = STSAutoRequest(wind,IText,OK,CANCEL,NULL,NULL,plen+60,100);
      else
         retval = STSAutoRequest(wind,IText,OK,OK,NULL,NULL,plen+60,100);
   }
   else
   {
      /* Free up the IntuiText's */
      if(IText  != NULL)   FreeIText(IText);
      if(OK     != NULL)   FreeIText(OK);
      if(CANCEL != NULL)   FreeIText(CANCEL);
      Die("Out of Memory! Unable to create text.");
   }
   
   /* Free up the IntuiText's */
   if(IText  != NULL)   FreeIText(IText);
   if(OK     != NULL)   FreeIText(OK);
   if(CANCEL != NULL)   FreeIText(CANCEL);
   
   return(retval);
}
