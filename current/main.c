/****************************************************************************

   Program:    AMPlot2
   File:       main.c
   
   Version:    V1.0
   Date:       12.03.92
   Function:   AMPlot graph plotting V2.0
   
   Copyright:  SciTech Software 1992
   Author:     Dr. Andrew C. R. Martin
   Address:    SciTech Software
               23, Stag Leys,
               Ashtead,
               Surrey,
               KT21 2TD.
   Phone:      +44 (0372) 275775
   EMail:      UUCP: cbmuk!cbmuka!scitec!amartin
               JANET: andrew@uk.ac.ox.biop
               
*****************************************************************************

   This program is copyright. Any copying without the permission of
   SciTech Software is illegal.

*****************************************************************************

   Description:
   ============

*****************************************************************************

   Usage:
   ======

*****************************************************************************

   Revision History:
   =================
   11.12.26 Function definitions in ANSI style: return types given (int
            where there was none), parameters declared in the list

****************************************************************************/
#define MAIN 1

#include "includes.h"
#include "menudefs.h"
#include <intuition/intuitionbase.h>
#include <graphics/display.h>
#include <workbench/startup.h>
#include <proto/icon.h>

/***************************************************************************/
/* Rexx externs
*/
extern char *Rexx_return;

/***************************************************************************/
/* Other externals
*/
extern struct WBStartup *WBenchMsg;   /* Used by ProcessToolTypes() to get 
                                         program name                      */

/***************************************************************************/
/*>main()
   ------
   AMPlot main program. Opens libraries, sets up parser and defaults, opens
   the display and calls the IDCMP loop.
   12.03.92 Original
   14.04.92 Moved SetDefaults() to after opening display.
   29.04.92 Added Rexx stuff
   05.05.92 Added CLI check
   01.07.92 Changed call to SetDefaults() to use display.FromCLI
   22.07.92 Added ShowFile().
*/
int main(int  argc,
         char **argv)
{
   if(argc > 0)                     /* Flag for running from CLI           */
      display.FromCLI = TRUE;
   else
      display.FromCLI = FALSE;

   strcpy(rexx.PortName,"AMPlot");  /* Default ARexx port name             */
   rexx.gotrexx     = FALSE;        /* To start, we don't have ARexx       */
   rexx.fromrexx    = FALSE;        /* Commands aren't from Rexx           */
   rexx.quitprogram = FALSE;        /* Flag to exit from Rexx              */
   rexx.empty       = FALSE;        /* Flag for empty graph from Rexx      */
   rexx.debug       = FALSE;        /* Flag for debugging Rexx             */
   rexx.rexxplot    = FALSE;        /* Plot hasn't been called from Rexx   */
   rexx.autoreplot  = TRUE;         /* We'll normally want auto replot     */
   
   OpenLibraries();                 /* Open and Amiga libraries            */
   InitParser();                    /* Initialise command parser           */
   OpenDisplay();                   /* Open the Amiga display              */
   SetDefaults(display.FromCLI);    /* Setup defaults and read tooltypes   */
   InitRexx();                      /* Start the ARexx interface           */
   if(argc==2)                      /* Show initial file                   */
   {
      LoadFileByName(argv[1],0);
      DoPlot(DEST_SCREEN, NULL);
   }
   IDCMPLoop();                     /* Main IDCMP loop                     */
   Cleanup();                       /* Clean up and close everything       */

   return(0);
}

#ifdef __linux__
/***************************************************************************/
/*>static int NewWindowSize(void)
   ------------------------------
   Linux only: the main window has been resized. The plot keeps its share
   of the window, the scaling is worked out again from the bounds (as
   SetScaling() does) and the graph is drawn again to fit. The message
   window is moved to stay below it.
   10.12.26 Original
*/
static int NewWindowSize(void)
{
   double XSize, YSize;

   /* Already done for this size (resizing sends several messages)   */
   if(MainWind->Width  == display.WXSize &&
      MainWind->Height == display.WYSize)
      return(0);

   display.WXSize = MainWind->Width;
   display.WYSize = MainWind->Height;
   display.width  = (int)(WIDTH  * (double)display.WXSize / 640.0 + 0.5);
   display.height = (int)(HEIGHT * (double)display.WYSize / 400.0 + 0.5);
   display.xoff   = (display.WXSize - display.width)  / 2;
   display.yoff   = (display.WYSize - display.height) / 2;

   if(graph.maxdata || rexx.empty)
   {
      if(graph.logx)
         XSize = log10(graph.xmax)-log10(graph.xmin);
      else
         XSize = graph.xmax-graph.xmin;
      if(graph.logy)
         YSize = log10(graph.ymax)-log10(graph.ymin);
      else
         YSize = graph.ymax-graph.ymin;

      graph.XScale  = display.width/XSize;
      graph.XPScale = 1.0/XSize;
      graph.YScale  = display.height/YSize;
      graph.YPScale = 1.0/YSize;

      if(graph.style == STYLE_PIE)  /* Same scaling in both directions */
      {
         if(graph.XScale < graph.YScale)
         {
            graph.YScale   = graph.XScale;
            graph.YPScale  = graph.XPScale;
         }
         else
         {
            graph.XScale   = graph.YScale;
            graph.XPScale  = graph.YPScale;
         }
      }
   }

   MoveMessageWindow(MainWind->LeftEdge,
                     MainWind->TopEdge + MainWind->Height);

   ClearWindow(MainWind);
   RefreshScreen();
   return(0);
}
#endif

/***************************************************************************/
/*>IDCMPLoop(void)
   ---------------
   The main IDCMP loop which waits for the user to interact with the AMPlot
   window.
   12.03.92 Original
   29.04.92 Added wait on REXX
   12.06.92 Added clear of rexx.replot flag
   02.07.92 Corrected replot destination (not always screen!). Clear
            rexx.fromrexx when a menu event occurs.
   09.07.92 Added check of rexx.autoreplot and rexx.forcereplot flags
   10.12.26 Linux: IDCMP_NEWSIZE, the window was resized
*/
int IDCMPLoop(void)
{
   struct IntuiMessage  *message;
   ULONG                Signals;
   ULONG                MIClass;
   APTR                 MIAddress;
   USHORT               MICode;
   int                  MouseX,
                        MouseY;

   for(;;)
   {
      Signals = Wait(1<<MainWind->UserPort->mp_SigBit | RXIL_WAITFLAG);
      
      if(FlagIsSet(Signals, RXIL_WAITFLAG))
      {
         rexx.replot      = FALSE;
         rexx.forcereplot = FALSE;
         RxilCheckPort();

         ProcessReturns();
         
         if(Rexx_return != NULL)
         {
            ReqMessage2(MainWind,"Function macro returned:",Rexx_return,0);

            /* Notify that we've used the return value */
            RexxReturnUsed();
         }

         if(rexx.quitprogram) QuitProgram((APTR) 1);

         if((rexx.replot && rexx.autoreplot) || rexx.forcereplot)
         {
            if(output.plottype == DEST_SCREEN) ClearWindow(MainWind);
            DoPlot(output.plottype,output.fh);
            rexx.replot       = FALSE;
            rexx.forcereplot  = FALSE;
         }
      }
      else
      {
         while((message=(struct IntuiMessage *)GetMsg(MainWind->UserPort))!=NULL)
         {
            MIClass     = message->Class;
            MICode      = message->Code;
            MIAddress   = message->IAddress;
            MouseX      = message->MouseX;
            MouseY      = message->MouseY;
   
            ReplyMsg((struct Message *)message);
   
            rexx.fromrexx = FALSE;

            switch(MIClass)
            {
            case IDCMP_GADGETUP:
               if(MIAddress)
               {
                  HandleSTSGadget(MainWind, (struct Gadget *)MIAddress);
                  HandleGadget((struct Gadget *)MIAddress);
               }
               break;
            case IDCMP_MENUPICK:
               if(MICode) HandleMenu(MICode);
               break;
            case IDCMP_CLOSEWINDOW:
               QuitProgram(NULL);
               break;
            case IDCMP_MOUSEBUTTONS:
               /* We're not interested in these at this point. */
               break;
#ifdef __linux__
            case IDCMP_NEWSIZE:              /* 10.12.26                */
               NewWindowSize();
               break;
#endif
            default:
#ifdef DEBUG
               printf("Unhandled IDCMP message\n");
#endif
               break;
            }
         }
      }
   }
   return(0);
}

/***************************************************************************/
/*>Cleanup(void)
   -------------
   Remove menu, close window, free memory for menus and gadgets, close
   libraries.
   12.03.92 Original
   05.04.92 Added Close AslBase
   06.04.92 Added Close MyScreen
   08.04.92 Moved STS cleanup out of if(MainWind)
   16.04.92 Explicitly free allocated memory for lists
   05.05.92 Added Close DiskfontBase
   06.05.92 Added free() of FontTable[], call to FreeAmigaFonts(), 
            and FreeRaster()
   23.06.92 Added Close Dos library
   01.07.92 Added Close Icon library. Added remove message window.
   09.07.92 Added Close plot file
   13.07.92 Added casts to CloseLibrary() calls
   16.07.92 Added Close iffparse library.
*/
int Cleanup(void)
{
   DATASET  *d;
   int      j;
   
   if(output.fh)     Close((BPTR)output.fh);
   if(rexx.gotrexx)  CloseREXX(MainWind,0);

   RemoveMessageWindow();

   if(MainWind)
   {
      ClearMenuStrip(MainWind);
      CloseWindow(MainWind);
      MainWind = NULL;
   }
   if(MyScreen)
   {
      CloseScreen(MyScreen);
      MyScreen = NULL;
   }

   FreeAllGadgets();
   if(MenuStrip) FreeSTSMenus(MenuStrip);

   FreeAmigaFonts();
   
   if(TBuf) FreeRaster(TBuf,RASX,RASY);

   if(IconBase)
   {
      CloseLibrary((struct Library *)IconBase);
      IconBase = NULL;
   }
   if(DosBase)
   {
      CloseLibrary((struct Library *)DosBase);
      DosBase = NULL;
   }
   if(GfxBase)
   {
      CloseLibrary((struct Library *)GfxBase);
      GfxBase = NULL;
   }
   if(DiskfontBase)
   {
      CloseLibrary((struct Library *)DiskfontBase);
      DiskfontBase = NULL;
   }
   if(IntuitionBase)
   {
      CloseLibrary((struct Library *)IntuitionBase);
      IntuitionBase = NULL;
   }
   if(AslBase)
   {
      CloseLibrary((struct Library *)AslBase);
      AslBase = NULL;
   }
   if(IFFParseBase)
   {
      CloseLibrary((struct Library *)IFFParseBase);
      IFFParseBase = NULL;
   }
   
   /* Free memory for extra labels */
   FREELIST(labels,TEXTLIST);

   /* Free allocated memory for data */
   for(d=data; d!=NULL; NEXT(d))
   {
      if(d->x)    free(d->x);
      if(d->y)    free(d->y);
      if(d->ep)   free(d->ep);
      if(d->em)   free(d->em);
   }
   FREELIST(data,DATASET);
   data = NULL;
   
   /* Free allocated memory for font translation table */
   for(j=0; j<MAXTRANS; j++)
   {
      if(FontTable[j].PSFont)    free(FontTable[j].PSFont);
      if(FontTable[j].AmigaFont) free(FontTable[j].AmigaFont);
   }

   return(0);
}

/***************************************************************************/
/*>OpenLibraries(void)
   -------------------
   Open Amiga libraries.
   12.03.92 Original
   05.05.92 Added setting of OSVersion variable and font library
   23.06.92 Added Dos library
   01.07.92 Added icon library
   16.07.93 Added iffparse library
*/
int OpenLibraries(void)
{
   if ((IntuitionBase=(struct IntuitionBase *)
               OpenLibrary("intuition.library",INTUITION_REV)) == NULL)
               Die("Unable to open Intuition library");

   if ((GfxBase=(struct GfxBase *)
               OpenLibrary("graphics.library",GRAPHICS_REV)) == NULL)
               Die("Unable to open Graphics library");

   if ((DosBase=(struct DosBase *)
               OpenLibrary("dos.library",DOS_REV)) == NULL)
               Die("Unable to open Dos library");

   if ((IconBase=(struct Library *)
               OpenLibrary("icon.library",0)) == NULL)
               Die("Unable to open Icon library");

   if ((DiskfontBase=(struct DiskfontBase *)
               OpenLibrary("diskfont.library",DISKFONT_REV)) == NULL)
               Die("Unable to open Diskfont library");

   AslBase=(struct Library *)OpenLibrary("asl.library",ASL_REV);
   /* We don't make any checks as AslBase isn't essential */

   IFFParseBase=(struct Library *)OpenLibrary("iffparse.library",0L);
   /* We don't make any checks as iffparse isn't essential */


   display.OSVersion = IntuitionBase->LibNode.lib_Version;

   return(0);
}

/***************************************************************************/
/*>OpenDisplay(void)
   -----------------
   Open the main window, build and attach menus, build the requester 
   NewWindow structures.
   12.03.92 Original
   06.04.92 Added screen opening
   06.05.92 Added init of fill/flood raster
   01.07.92 Added message window, new sizing and centering of display
   17.07.92 Added OffMenu() for DR2D if no iffparse.library
   22.07.92 Added setting of display.shanghai if public screen opened
   10.12.26 Linux: sizes in the desktop's pixels (display.ppt). Main
            window can be resized; smaller message window (a third of
            the width), which can be resized
   11.12.26 Linux: default palette has colours 0 and 2 swapped (white
            background, grey colour 2)
   11.12.26 Linux: display.lpp, screen pixels a point for line
            thicknesses
*/
int OpenDisplay(void)
{
   struct   NewWindow      *nw;
   int                     ScrHeight,
                           ScrWidth,
                           ConTop;
#ifdef __linux__
   int                     MsgHeight;
   LONG                    HostWidth,
                           HostHeight;
#endif

   /************* Screen *************/
   struct NewScreen NewScreenStructure = {
   	0,0,	         /* screen XY origin relative to View      */
   	640,512,       /* screen width and height                */
   	2,	            /* screen depth (number of bitplanes)     */
   	0,1,	         /* detail and block pens                  */
   	LACE|HIRES,    /* display modes for this screen          */
   	CUSTOMSCREEN,	/* screen type                            */
   	NULL,	         /* pointer to default screen font         */
   	NULL,	         /* screen title                           */
   	NULL,	         /* first in list of custom screen gadgets */
   	NULL	         /* pointer to custom BitMap structure     */
   };


   /* Get WB display size to modify height */
   GetScreenSizes(&ScrHeight, &ScrWidth);
#ifdef __linux__
   /* 10.12.26 Everything is display.ppt times larger, in the desktop's
      own pixels: the windows on the screen are drawn at its resolution,
      rather than in Amiga pixels enlarged */
   display.ppt = HostScale();
   display.lpp = SCREENPIXPERPT;                         /* 11.12.26 */
   ScrHeight = (int)(ScrHeight * display.ppt + 0.5);
   ScrWidth  = (int)(ScrWidth  * display.ppt + 0.5);
   NewScreenStructure.Width  = (int)(640 * display.ppt + 0.5);
   NewScreenStructure.Height = ScrHeight;
   /* As large as the desktop's room for windows, so the main window can
      be made that large */
   HostDisplaySize(&HostWidth, &HostHeight);
   if(HostWidth  > NewScreenStructure.Width)
      NewScreenStructure.Width  = HostWidth;
   if(HostHeight > NewScreenStructure.Height)
      NewScreenStructure.Height = HostHeight;

   /* 10.12.26 Colours for the pens' own colours (SCREENDEPTH)       */
   NewScreenStructure.Depth = SCREENDEPTH;

   /* The message window: four lines of text, with its title bar and
      bottom border */
   MsgHeight = (int)(4 * 8 * display.ppt + 0.5) + 14;

   /* Set up our display structure to store this info */
   display.WXSize    = (int)(640 * display.ppt + 0.5);
   display.WYSize    = (int)(400 * display.ppt + 0.5);
#else
   NewScreenStructure.Height = ScrHeight;

   /* Set up our display structure to store this info */
   display.WXSize    = 640;
   display.WYSize    = 400;
#endif
   display.NColours  = 4;
   display.shanghai  = FALSE;

   /* Open as a public screen if this is V2.0 or above */
   if(display.OSVersion >= 36)
   {
      UWORD PenArray[] = {~0};

      /* Centre the screen */
      NewScreenStructure.LeftEdge = (int)((ScrWidth-display.WXSize)/2);

      if((MyScreen = (struct Screen *)OpenScreenTags(&NewScreenStructure,
                                                     SA_PubName,PUBSCREEN,
                                                     SA_Pens,PenArray,
                                                     TAG_DONE))==NULL)
      {
         /* Try to open the screen as private */
         if((MyScreen = (struct Screen *)OpenScreenTags(&NewScreenStructure,
                                                        SA_Pens,PenArray,
                                                        TAG_DONE))==NULL)

         {
            Die("Unable to open screen");
         }
      }
      else
      {
         /* We managed to open a public type screen, so make it public */
         PubScreenStatus(MyScreen, 0L);
         display.shanghai = TRUE;
      }
   }
   else
   {
      if((MyScreen = (struct Screen *)OpenScreen(&NewScreenStructure))==NULL)
      {
         Die("Unable to open screen");
      }
   }
   
   ShowTitle(MyScreen,FALSE);
#ifdef __linux__
   /* 11.12.26 Default palette: colour 0 (the background) white and
      colour 2 grey, the Workbench's colours 0 and 2 swapped
   */
   SetRGB32(&MyScreen->ViewPort, 0, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF);
   SetRGB32(&MyScreen->ViewPort, 2, 0xAAAAAAAA, 0xAAAAAAAA, 0xAAAAAAAA);
   SyncComplementColours();                    /* 10.12.26             */
#endif

   /* Calculate top position of message window */
   ConTop = display.WYSize;
#ifdef __linux__
   /* 10.12.26 in desktop pixels; a smaller message window */
   if(ConTop + MsgHeight > ScrHeight)
      ConTop = ScrHeight-MsgHeight;
#else
   if(ConTop + 100 > ScrHeight)
      ConTop = ScrHeight-100;
#endif

   /* Build and open main window */
#ifdef DEMO_VERSION
   nw = BuildWindow(MyScreen,0,0,display.WXSize,display.WYSize,
                    "AMPlot2 Demo Version ©SciTech Software, 1992",0,1);
#else
   nw = BuildWindow(MyScreen,0,0,display.WXSize,display.WYSize,
                    "AMPlot2 ©SciTech Software, 1992",0,1);
#endif
   nw->IDCMPFlags |= IDCMP_CLOSEWINDOW;
   nw->IDCMPFlags |= IDCMP_MENUPICK;
   nw->IDCMPFlags |= IDCMP_MOUSEBUTTONS;
   /* Stop us from dragging the window */
   nw->Flags &= ~WFLG_DRAGBAR;
#ifdef __linux__
   /* 10.12.26 It can be resized: the graph is drawn again to fit
      (IDCMPLoop(), NewWindowSize())
   */
   nw->Flags      |= WFLG_SIZEGADGET;
   nw->IDCMPFlags |= IDCMP_NEWSIZE;
   nw->MinWidth    = (int)(320 * display.ppt + 0.5);
   nw->MinHeight   = (int)(200 * display.ppt + 0.5);
#endif

#ifdef __linux__
   /* 10.12.26 drawn in the desktop's pixels */
   if((MainWind = OpenWindowTags(nw, WA_HostPixels, TRUE, TAG_DONE)) == NULL)
      Die("Unable to open window");
#else
   if((MainWind = OpenWindow(nw)) == NULL)
      Die("Unable to open window");
#endif

   /* Create message window */
#ifdef DEMO_VERSION
   if(CreateMessageWindow(MyScreen,"AMPlot2 Demo Version: Messages","AMPlot.con",
                          0,ConTop,display.WXSize,100))
      RemoveMessageWindow();
#else
#ifdef __linux__
   /* 10.12.26 in desktop pixels; smaller: a third of the main window's
      width */
   if(CreateMessageWindow(MyScreen,"AMPlot2: Messages","AMPlot.con",
                          0,ConTop,display.WXSize/3,MsgHeight))
      RemoveMessageWindow();
#else
   if(CreateMessageWindow(MyScreen,"AMPlot2: Messages","AMPlot.con",
                          0,ConTop,display.WXSize,100))
      RemoveMessageWindow();
#endif
#endif
      
   /* Set up other stuff for main window */
   rp = MainWind->RPort;
   
   /* Set up Area and Temp Raster for Fills */
   InitArea(&AInfo,AreaBuf,(int)(ABUFFSIZE/2.5));
   rp->AreaInfo = &AInfo;
   if((TBuf = (PLANEPTR)AllocRaster(RASX,RASY)) == NULL)
      Die("No memory for fill raster.");

   rp->TmpRas = (struct TmpRas *)InitTmpRas(&TRas,TBuf,RASSIZE(RASX,RASY));
      
   /* Set up menus and attach to window */
   MenuStrip = BuildAllMenus(MyScreen);
   SetMenuStrip(MainWind, MenuStrip);
   
   /* Switch off the IFF-DR2D menu item if we don't have iffparse.library  */
   if(IFFParseBase == NULL) OffMenu(MainWind, MenuNumDR2D);

#ifdef DEMO_VERSION
   OffMenu(MainWind,MenuNumPlot);
#endif
   
   /* Set up requester windows */
   BuildAllWindows(MyScreen);
   
   /* Text, etc in JAM1 mode */
   SetDrMd(rp,JAM1);

   return(0);
}

/***************************************************************************/
/*>HandleMenu(USHORT firstcode)
   ----------------------------
   Handle linked list of menu selections.
   12.03.92 Original
   06.04.92 Calls DoPlot() on screen after each menu activity
   02.07.92 Moved ClearWindow() to AMInitPlot(). Calls RefreshScreen()
            rather than DoPlot() directly
   24.07.92 Added UpdateChecks()
*/
int HandleMenu(USHORT firstcode)
{
   struct MenuItem *item;
   USHORT nextcode = firstcode;

   /* If nothing actually selected, just return */
   if(firstcode == MENUNULL) return(0);

   /* Walk the linked list of menu actions */
   while(nextcode != MENUNULL)
   {
      item     = (struct MenuItem *)ItemAddress(MenuStrip, (long)nextcode);
      HandleEvent((APTR)item);
      nextcode = item->NextSelect;
   }
   
   /* Update the check marks in case of multi-selection */
   UpdateChecks();
   
   /* Replot the graph */
   RefreshScreen();
   
   return(0);
}

/***************************************************************************/
/*>RefreshScreen(void)
   -------------------
   Calls DoPlot() on the screen
   02.07.92 Original
*/
int RefreshScreen(void)
{
   output.plottype = DEST_SCREEN;
   output.fh       = NULL;
   
   DoPlot(DEST_SCREEN,NULL);
   return(0);
}

/***************************************************************************/
/*>HandleGadget(struct Gadget *gadget)
   -----------------------------------
   Dispatch gadget messages.
   12.03.92 Original
*/
int HandleGadget(struct Gadget *gadget)
{
   return(0);
}

/***************************************************************************/
/*>HandleEvent(APTR object)
   ------------------------
   Dispatch menu events.
   12.03.92 Original.
   30.03.92 Modified MenuEdit to call OpenFile() directly.
   31.03.92 Modified MenuSave to call SaveAsFile() directly.
   05.05.92 Added Rexx menu handling
   12.06.92 Removed fill grey/hatch items and replaced with requester
   02.07.92 Added MenuPalette
   13.07.92 Added MenuScrBack
   20.07.92 Added DEMO_VERSION conditional
   07.08.92 Added RemoveFills()
   11.12.26 Added MenuSVG
   11.12.26 Added MenuPNG
   11.12.26 Added MenuPDF
*/
int HandleEvent(APTR object)
{
   if(object == (APTR)MenuOpen)     { OpenFile(object);        return(0); }
   if(object == (APTR)MenuSave)     { SaveAsFile(object);      return(0); }
   if(object == (APTR)MenuSaveAs)   { SaveAsFile(object);      return(0); }
   if(object == (APTR)MenuEdit)     { OpenFile(object);        return(0); }
   if(object == (APTR)MenuPaper)    { SetPaper(object);        return(0); }
   if(object == (APTR)MenuSetPens)  { SetPens(object);         return(0); }
   if(object == (APTR)MenuPalette)  { SetPalette(object);      return(0); }
   if(object == (APTR)MenuScrBack)  { ScreenToBack(MyScreen);  return(0); }
   if(object == (APTR)MenuAbout)    { About(object);           return(0); }
   if(object == (APTR)MenuQuit)     { QuitProgram(object);     return(0); }
#ifndef DEMO_VERSION
   if(object == (APTR)MenuPS)       { PlotPS(object);          return(0); }
   if(object == (APTR)MenuHPGL)     { PlotHPGL(object);        return(0); }
   if(object == (APTR)MenuDR2D)     { PlotDR2D(object);        return(0); }
   if(object == (APTR)MenuSVG)      { PlotSVG(object);         return(0); }
   if(object == (APTR)MenuPDF)      { PlotPDF(object);         return(0); }
   if(object == (APTR)MenuPNG)      { PlotPNG(object);         return(0); }
#endif
   if(object == (APTR)MenuXY)       { StyleXY(object);         return(0); }
   if(object == (APTR)MenuScatter)  { StyleScatter(object);    return(0); }
   if(object == (APTR)MenuBar)      { StyleBar(object);        return(0); }
   if(object == (APTR)MenuPie)      { StylePie(object);        return(0); }
   if(object == (APTR)MenuErrors)   { ToggleErrors(object);    return(0); }
   if(object == (APTR)MenuEject)    { EjectSlice(object);      return(0); }
   if(object == (APTR)MenuLineSet)  { SetLine(object);         return(0); }
   if(object == (APTR)MenuBarSet)   { SetBar(object);          return(0); }
   if(object == (APTR)MenuPieSet)   { SetPie(object);          return(0); }
   if(object == (APTR)MenuLogX)     { ToggleLogX(object);      return(0); }
   if(object == (APTR)MenuLogY)     { ToggleLogY(object);      return(0); }
   if(object == (APTR)MenuBoxed)    { ToggleBoxed(object);     return(0); }
   if(object == (APTR)MenuGrid)     { ToggleGrid(object);      return(0); }
   if(object == (APTR)MenuAxes)     { SetAxes(object);         return(0); }
   if(object == (APTR)MenuFZero)    { ToggleFZero(object);     return(0); }
   if(object == (APTR)MenuTitle)    { SetTitle(object);        return(0); }
   if(object == (APTR)MenuAxTitle)  { SetAxTitle(object);      return(0); }
   if(object == (APTR)MenuAxLabel)  { SetAxLabel(object);      return(0); }
   if(object == (APTR)MenuKey)      { SetKey(object);          return(0); }
   if(object == (APTR)MenuLabel)    { SetLabel(object);        return(0); }
   if(object == (APTR)MenuPen)      { ChangePen(object);       return(0); }
   if(object == (APTR)MenuFillType) { FillControl(object);     return(0); }
   if(object == (APTR)MenuRegress)  { SetRegress(object);      return(0); }
   if(object == (APTR)MenuRobust)   { ToggleRobust(object);    return(0); }
   if(object == (APTR)MenuFourier)  { SetFourier(object);      return(0); }
   if(object == (APTR)MenuRexxFit)  { RexxFit(object);         return(0); }
   if(object == (APTR)MenuRexx)     { InstallMacro(object);    return(0); }
   if(object == (APTR)MenuRunRexx)  { RunMacro(object);        return(0); }
   if(object == (APTR)MenuDebRexx)  { ToggleRexxDeb(object);   return(0); }
   if(object == (APTR)MenuLS1)      { SetLineDash(object);     return(0); }
   if(object == (APTR)MenuLS2)      { SetLineDash(object);     return(0); }
   if(object == (APTR)MenuLS3)      { SetLineDash(object);     return(0); }
   if(object == (APTR)MenuLS4)      { SetLineDash(object);     return(0); }
   if(object == (APTR)MenuLS5)      { SetLineDash(object);     return(0); }
   if(object == (APTR)MenuLS6)      { SetLineDash(object);     return(0); }
   if(object == (APTR)MenuFT1)      { SetFillType(object);     return(0); }
   if(object == (APTR)MenuFT2)      { SetFillType(object);     return(0); }
   if(object == (APTR)MenuFT3)      { SetFillType(object);     return(0); }
   if(object == (APTR)MenuFT4)      { SetFillType(object);     return(0); }
   if(object == (APTR)MenuFT5)      { SetFillType(object);     return(0); }
   if(object == (APTR)MenuFT6)      { SetFillType(object);     return(0); }
   if(object == (APTR)MenuNoFills)  { RemoveFills(object);     return(0); }

   return(0);
}

/***************************************************************************/
/*>SetDefaults(int NoTooltypes)
   ----------------------------
   Set default values for everything then parse Tooltypes
   12.03.92 Original
   30.03.92 Various additions
   31.03.92 Various additions
   01.04.92 Various additions, added DoTooltypes parameter
   02.04.92 Various additions
   03.04.92 Various additions, init extra labels list
   07.04.92 Various additions
   29.04.92 Added userprec
   01.05.92 Added rexx fitting defaults
   07.05.92 Added EPSF, changed tick lengths
   08.05.92 Added alternate font
   08.06.92 Added setting fill list
   12.06.92 Added PS hatch support
   17.06.92 Added piestyle init
   01.07.92 Swapped logic of parameter (NoToolTypes rather than DoToolTypes).
            Added call to ProcessToolTypes()
   03.07.92 Added bits found from implementing file commands.
   06.07.92 Added directory.
   09.07.92 Set output.fh = NULL
   22.07.92 Changed default shrink to 20% (as AMPlot V1.0)
   24.07.92 Added graph.fzero and call to UpdateChecks(). Disable Pie menu
            item by default; re-enabled if one data column.
   30.07.92 Added blanking of ARexx macro name.
   04.08.92 Added setting of graph.boxed, graph.grid, graph.(x|y)key,
            graph.(X|Y|XP|YP)Scale, graph.usekey, graph.usertitlepos,
            graph.nplots, graph.maxdata, piestyle.D3, Defaults.Key(X|Y),
            rexx.(various)
   13.08.92 Now switches off pie setup as well as pie
   15.09.92 Added output.fixbounds
   10.12.26 Linux: plot size in the desktop's pixels (display.ppt)
   10.12.26 Linux: pens start with no colours of their own
   11.12.26 Regression and Rexx fit information file names
*/
int SetDefaults(int NoTooltypes)
{
   int         j;
   STATICTEXT  atext;
   
   /* Graph */
   graph.xmin           = 0.0;                  /* Graph dimensions        */
   graph.xmax           = 0.0;
   graph.ymin           = 0.0;
   graph.ymax           = 0.0;
   graph.xtick          = 0.0;                  /* Tick spacing            */
   graph.ytick          = 0.0;
   graph.xsub           = 0.0;                  /* Subtick spacing         */
   graph.ysub           = 0.0;
   graph.xkey           = 0.0;
   graph.ykey           = 0.0;
   graph.ebarwidth      = 5;                    /* Error bar width (pt)    */
   graph.dpsize         = 12;                   /* Size of datapoint marks */
   graph.XScale         = 1.0;
   graph.YScale         = 1.0;
   graph.XPScale        = 1.0;
   graph.YPScale        = 1.0;
   graph.style          = STYLE_LINE;
   graph.errors         = FALSE;                /* Error bars              */
   graph.columns        = 2;                    /* Number of columns       */
   graph.logx           = FALSE;
   graph.logy           = FALSE;
   graph.boxed          = FALSE;
   graph.grid           = FALSE;
   graph.fzero          = FALSE;
   graph.noxlabels      = FALSE;
   graph.noylabels      = FALSE;
   graph.centrexlabels  = FALSE;
   graph.xprecision     = 0;
   graph.yprecision     = 0;
   graph.usekey         = FALSE;
   graph.userbounds     = FALSE;
   graph.userticks      = FALSE;
   graph.usersub        = FALSE;
   graph.usertitlepos   = FALSE;
   graph.userprec       = FALSE;
   graph.clip           = TRUE;                 /* Clip to bounds          */
   graph.subtick        = FALSE;
   graph.CurrentKey     = 0;                    /* Current dataset for key */
   graph.nplots         = 0;
   graph.nlabels        = 0;                    /* Number of `extra' labels*/
   graph.CurrentLabel   = 0;                    /* Current `extra' label   */
   graph.maxdata        = 0;

   /* Associated menu items */
   Check(MenuXY);
   Uncheck(MenuScatter);
   Uncheck(MenuBar);
   Uncheck(MenuPie);
   
   /* Defaults */
   Defaults.KeyPSSize         = 10.0;              /* Key PostScript size  */
   Defaults.LabelPSSize       = 10.0;              /* Lab PostScript size  */
   Defaults.KeyX              = 0.0;
   Defaults.KeyY              = 0.0;
   Defaults.KeyAmigaSize      = 10;                /* Key Amiga size       */
   Defaults.LabelAmigaSize    = 10;                /* Lab Amiga size       */
   strcpy(Defaults.KeyPSFont,     "Times-Roman");  /* Key PostScript font  */
   strcpy(Defaults.LabelPSFont,   "Times-Roman");  /* Lab PostScript font  */
   strcpy(Defaults.KeyAmigaFont,  "Times");        /* Key Amiga font       */
   strcpy(Defaults.LabelAmigaFont,"Times");        /* Lab Amiga font       */
   getcd(0,Defaults.directory);                    /* Default directory    */

   /* Paper */
   output.xsize            = 4.625;
   output.ysize            = 3.0;
   output.xoffset          = 2.5;
   output.yoffset          = 7.4;
   output.ticklen          = 5.0;
   output.subticklen       = 2.0;
   output.hatchthick       = 0.5;
   output.hatchspace       = 2.0;
   output.xmargin          = 0.58;              /* Paper margin for HPGL   */
   output.ymargin          = 0.1465;
   output.fh               = NULL;
   output.plottype         = DEST_SCREEN;
   output.hatching         = FALSE;
   output.filename[0]      = '\0';
   output.fixbounds        = TRUE;
   EPSF                    = FALSE;

   
   /* Pens */
   pens[0].colour       = 1;                    /* Plot colour             */
   pens[1].colour       = 2;
   pens[2].colour       = 3;
   pens[3].colour       = 2;
   pens[4].colour       = 3;
   pens[5].colour       = 1;
   pens[0].screencolour = 1;                    /* Screen colour           */
   pens[1].screencolour = 2;
   pens[2].screencolour = 3;
   pens[3].screencolour = 2;
   pens[4].screencolour = 3;
   pens[5].screencolour = 1;
   pens[0].thickness    = 1.0;                  /* Plot thickness          */
   pens[1].thickness    = 0.5;
   pens[2].thickness    = 1.5;
   pens[3].thickness    = 2.0;
   pens[4].thickness    = 0.25;
   pens[5].thickness    = 1.0;
   pens[0].mark         = 0;                    /* Mark number             */
   pens[1].mark         = 0;
   pens[2].mark         = 0;
   pens[3].mark         = 0;
   pens[4].mark         = 0;
   pens[5].mark         = 0;
   pens[0].join         = FALSE;                /* Join scatter            */
   pens[1].join         = FALSE;
   pens[2].join         = FALSE;
   pens[3].join         = FALSE;
   pens[4].join         = FALSE;
   pens[5].join         = FALSE;
#ifdef __linux__
   {
      int pen;                                  /* 10.12.26 Palette colours */
      for(pen=0; pen<MAXPEN; pen++)
      {
         pens[pen].ownrgb = FALSE;
         pens[pen].rgb    = 0;
      }
   }
#endif
   
   /* Barchart style details */
   barstyle.shrink      = 200.0/20.0;           /* 20% shrink factor       */
   barstyle.style       = STYLE_OVERLAYED;
   barstyle.shrinkall   = FALSE;
   barstyle.fillall     = TRUE;
   barstyle.D3          = FALSE;
   barstyle.nbar        = 0;
   barstyle.CurrentBar  = 0;                    /* Current bar for labels  */
   barstyle.uselabels   = FALSE;                /* Use bar labels          */

   /* Graph title */
   GTitle.text[0]       = '\0';                 /* Times-Roman 14pt        */
   GTitle.x             = 0.0;
   GTitle.y             = 0.0;
   GTitle.PSSize        = 14;
   GTitle.AmigaSize     = 14;
   strcpy(GTitle.PSFont,   "Times-Roman");
   strcpy(GTitle.AmigaFont,"Times");
   
   /* X-axis title */
   XTitle.text[0]       = '\0';                 /* Times-Roman 10pt        */
   XTitle.x             = 0.0;
   XTitle.y             = 0.0;
   XTitle.PSSize        = 10;
   XTitle.AmigaSize     = 10;
   strcpy(XTitle.PSFont,   "Times-Roman");
   strcpy(XTitle.AmigaFont,"Times");
   
   /* Y-axis title */
   YTitle.text[0]       = '\0';                 /* Times-Roman 10pt        */
   YTitle.x             = 0.0;
   YTitle.y             = 0.0;
   YTitle.PSSize        = 10;
   YTitle.AmigaSize     = 10;
   strcpy(YTitle.PSFont,   "Times-Roman");
   strcpy(YTitle.AmigaFont,"Times");
   
   /* X-axis title */
   XLabel.text[0]       = '\0';                 /* Times-Roman 10pt        */
   XLabel.x             = 0.0;
   XLabel.y             = 0.0;
   XLabel.PSSize        = 10;
   XLabel.AmigaSize     = 10;
   strcpy(XLabel.PSFont,   "Times-Roman");
   strcpy(XLabel.AmigaFont,"Times");
   
   /* Y-axis title */
   YLabel.text[0]       = '\0';                 /* Times-Roman 10pt        */
   YLabel.x             = 0.0;
   YLabel.y             = 0.0;
   YLabel.PSSize        = 10;
   YLabel.AmigaSize     = 10;
   strcpy(YLabel.PSFont,   "Times-Roman");
   strcpy(YLabel.AmigaFont,"Times");
   
   /* Fitting */
   fitting.smooth_pts      = 5.0;
   fitting.regress_tol     = 0.00001;
   fitting.rexx_tol        = 0.00001;
   fitting.regression      = FALSE;             /* SVD Linear regression   */
   fitting.robust          = FALSE;             /* Robust straight line    */
   fitting.fourier         = FALSE;             /* Fourier smoothing       */
   fitting.rexx            = FALSE;             /* ARexx fitting routine   */
   fitting.regress_npoly   = 2;
   fitting.rexx_npoly      = 2;
   fitting.regress_write   = FALSE;
   fitting.rexx_write      = FALSE;
   fitting.rexxmacro[0]    = '\0';
   fitting.regress_file[0] = '\0';     /* 11.12.26 FitFile(). Not
                                          regress_sigok or rexx_sigok:
                                          reloading the same data does not
                                          write them again                */
   fitting.rexx_file[0]    = '\0';
   
#ifdef __linux__
   /* 10.12.26 in desktop pixels */
   display.width           = (int)(WIDTH  * display.ppt + 0.5);
   display.height          = (int)(HEIGHT * display.ppt + 0.5);
#else
   display.width           = WIDTH;
   display.height          = HEIGHT;
#endif
   display.xoff            = (display.WXSize - display.width)  / 2;
   display.yoff            = (display.WYSize - display.height) / 2;

   rexx.value              = 0.0;
   rexx.current            = NULL;
   rexx.fromrexx           = FALSE;
   rexx.rexxplot           = FALSE;
   rexx.replot             = FALSE;
   rexx.quitprogram        = FALSE;
   rexx.empty              = FALSE;
   rexx.debug              = FALSE;
   rexx.autoreplot         = TRUE;
   rexx.forcereplot        = FALSE;
   rexx.RexxMacro[0]       = '\0';

   /* Pie style */
   piestyle.start          = 0.0;
   piestyle.eject          = 25.0;
   piestyle.D3             = FALSE;
   
   /* Update check marks to match these flags */
   UpdateChecks();

   /* Disable pie menu items */
   OffMenu(MainWind, MenuNumPie);
   OffMenu(MainWind, MenuNumPieSetup);

   if(!NoTooltypes)  ProcessToolTypes();

   /* Initialise `extra' label list */
   AllocExtraLabel();
   
   /***
    *** Use PS2AmigaFont to get the Alternate fontname
    ***/
   strcpy(atext.PSFont,"Alternate");
   PS2AmigaFont(&atext);
   /* Remove the .font part */
   for(j=0; j<strlen(atext.AmigaFont); j++)
   {
      if(atext.AmigaFont[j] == '.')
      {
         atext.AmigaFont[j] = '\0';
         break;
      }
   }
   if(!strcmp(atext.AmigaFont,"alternate"))
      strcpy(output.AltFont,"Times-Roman");
   else
      strcpy(output.AltFont,atext.AmigaFont);

   /*** Fill list ***/
   if(filllist) FREELIST(filllist, FILLITEM);
   filllist = NULL;

   return(0);
}

/***************************************************************************/
/*>OffPieMenus(void)
   -----------------
   Switch off menus not applicable to pie charts
   12.03.92 Framework
   10.07.92 Original
*/
int OffPieMenus(void)
{
   OffMenu(MainWind, MenuNumErrors);
   OffMenu(MainWind, MenuNumLogX);
   OffMenu(MainWind, MenuNumLogY);
   OffMenu(MainWind, MenuNumGrid);
   OffMenu(MainWind, MenuNumFZero);
   OffMenu(MainWind, MenuNumAxTitle);
   OffMenu(MainWind, MenuNumPen);
   OffMenu(MainWind, MenuNumLStyle);
   OffMenu(MainWind, MenuNumFit);

   return(0);
}

/***************************************************************************/
/*>OnPieMenus(void)
   ----------------
   Switch on menus not applicable to pie charts
   12.03.92 Framework
   10.07.92 Original
*/
int OnPieMenus(void)
{
   OnMenu(MainWind, MenuNumErrors);
   OnMenu(MainWind, MenuNumLogX);
   OnMenu(MainWind, MenuNumLogY);
   OnMenu(MainWind, MenuNumGrid);
   OnMenu(MainWind, MenuNumFZero);
   OnMenu(MainWind, MenuNumAxTitle);
   OnMenu(MainWind, MenuNumPen);
   OnMenu(MainWind, MenuNumLStyle);
   OnMenu(MainWind, MenuNumFit);

   return(0);
}

#ifdef __linux__
/***************************************************************************/
/*>SyncComplementColours(void)
   ---------------------------
   Linux only: the screen has SCREENDEPTH bitplanes, so COMPLEMENT drawing
   (the zoom box, etc.) turns palette colour n into colour 15-n, not 3-n.
   Colours 12 to 15 are made palette colours 0 to 3, so colour 15-n looks
   like 3-n, as it did. Call after changing the palette.
   10.12.26 Original
*/
int SyncComplementColours(void)
{
   ULONG rgb[3];
   int   i,
         top = (1 << SCREENDEPTH) - 1;

   for(i=0; i<4; i++)
   {
      GetRGB32(MyScreen->ViewPort.ColorMap, (ULONG)i, 1, rgb);
      SetRGB32(&MyScreen->ViewPort, (ULONG)(top-3+i), rgb[0], rgb[1], rgb[2]);
   }
   return(0);
}

/***************************************************************************/
/*>ScreenRGB(int colour)
   ---------------------
   Linux only: screen colour number colour as 0xRRGGBB.
   10.12.26 Original
*/
ULONG ScreenRGB(int colour)
{
   ULONG rgb[3];

   GetRGB32(MyScreen->ViewPort.ColorMap, (ULONG)colour, 1, rgb);
   return(((rgb[0] >> 24) << 16) | ((rgb[1] >> 24) << 8) | (rgb[2] >> 24));
}

/***************************************************************************/
/*>SetPenScreenColour(int pen)
   ---------------------------
   Linux only: if pen (0 to MAXPEN-1) has a colour of its own, puts it in
   the pen's screen colour (PENRGBBASE+pen) and has the pen draw in that.
   Otherwise leaves the pen's palette colour (screencolour) as it is.
   10.12.26 Original
*/
int SetPenScreenColour(int pen)
{
   ULONG rgb = pens[pen].rgb;

   if(pens[pen].ownrgb)
   {
      SetRGB32(&MyScreen->ViewPort, (ULONG)(PENRGBBASE+pen),
               ((rgb >> 16) & 0xFF) * 0x01010101UL,
               ((rgb >>  8) & 0xFF) * 0x01010101UL,
               ( rgb        & 0xFF) * 0x01010101UL);
      pens[pen].screencolour = PENRGBBASE+pen;
   }
   return(0);
}
#endif

/***************************************************************************/
/*>ClearWindow(struct Window *wind)
   --------------------------------
   Clears the specified RastPort with a rectfill
   06.04.92 Original
*/
int ClearWindow(struct Window *wind)
{
   SetAPen(wind->RPort,0);
   RectFill(wind->RPort,
            wind->BorderLeft,
            wind->BorderTop,
            wind->Width  - wind->BorderRight,
            wind->Height - wind->BorderBottom);
   return(0);
}

/***************************************************************************/
/*>ProcessToolTypes(void)
   ----------------------
   Alters defaults based on icon tool types. Handles the following
   tooltypes:
   
      Size=<x> <y>                  Output dimensions
      Offset=<x> <y>                Output offset
      HPGLMargin=<x> <y>            HPGL paper margins
      Title=<Font> <Size>           Title font and size
      XTitle=<Font> <Size>          X-axis title font and size 
      YTitle=<Font> <Size>          Y-axis title font and size 
      XLabel=<Font> <Size>          X-axis label font and size 
      YLabel=<Font> <Size>          Y-axis label font and size
      Key=<Font> <Size>             Key font and size
      Extralabel=<Font> <Size>      Extra label font and size
      Hatching=ON|OFF               Use hatching or shading
      HatchControl=<thick> <space>  Thickness and spacing of hatching
      Pen0=<R> <G> <B>              Pen colours
      Pen1=<R> <G> <B>
      Pen2=<R> <G> <B>
      Pen3=<R> <G> <B>
      DIR=<directory>               Default directory
      NOSHANGHAI                    Stops editor SHANGHAI under V2.0
      AXISBOUNDS                    EPSF bounding box set to size given by paper
   
   01.07.92 Original
   02.07.92 Added pen colours. Also rebuilds windows if colours have been
            set.
   06.07.92 Added default directory.
   04.08.92 Added NOSHANGHAI
   15.09.92 Added AXISBOUNDS
*/
int ProcessToolTypes(void)
{
   struct DiskObject *DiskObj = NULL;
   char   *valptr,
          string[80];
   double value,
          value2;
   int    ival1,
          ival2,
          ival3,
          redowindows = FALSE;
   
   
   if((DiskObj = (struct DiskObject *)
                 GetDiskObject(WBenchMsg->sm_ArgList->wa_Name)) != NULL)
   {
      /* Tooltype: Size=<x> <y>                       */
      if((valptr = FindToolType(DiskObj->do_ToolTypes,"Size")) != NULL)
         if(sscanf(valptr,"%lf %lf",&value,&value2) == 2)
         {
            output.xsize   = value;
            output.ysize   = value2;
         }
      
      /* Tooltype: Offset=<x> <y>                     */
      if((valptr = FindToolType(DiskObj->do_ToolTypes,"Offset")) != NULL)
         if(sscanf(valptr,"%lf %lf",&value,&value2) == 2)
         {
            output.xoffset = value;
            output.yoffset = value2;
         }
      
      /* Tooltype: HPGLMargin=<x> <y>                 */
      if((valptr = FindToolType(DiskObj->do_ToolTypes,"HPGLMargin")) != NULL)
         if(sscanf(valptr,"%lf %lf",&value,&value2) == 2)
         {
            output.xmargin = value;
            output.ymargin = value2;
         }

      /* Tooltype: Title=<font> <size>                */
      if((valptr = FindToolType(DiskObj->do_ToolTypes,"Title")) != NULL)
         if(sscanf(valptr,"%s %lf",string,&value) == 2) 
         {
            strcpy(GTitle.PSFont,string);
            GTitle.PSSize = value;
         }

      /* Tooltype: XAxTitle=<font> <size>             */
      if((valptr = FindToolType(DiskObj->do_ToolTypes,"XTitle")) != NULL)
         if(sscanf(valptr,"%s %lf",string,&value) == 2) 
         {
            strcpy(XTitle.PSFont,string);
            XTitle.PSSize = value;
         }

      /* Tooltype: YAxTitle=<font> <size>             */
      if((valptr = FindToolType(DiskObj->do_ToolTypes,"YTitle")) != NULL)
         if(sscanf(valptr,"%s %lf",string,&value) == 2) 
         {
            strcpy(YTitle.PSFont,string);
            YTitle.PSSize = value;
         }

      /* Tooltype: XLabel=<font> <size>               */
      if((valptr = FindToolType(DiskObj->do_ToolTypes,"XLabel")) != NULL)
         if(sscanf(valptr,"%s %lf",string,&value) == 2) 
         {
            strcpy(XLabel.PSFont,string);
            XLabel.PSSize = value;
         }

      /* Tooltype: YLabel=<font> <size>               */
      if((valptr = FindToolType(DiskObj->do_ToolTypes,"YLabel")) != NULL)
         if(sscanf(valptr,"%s %lf",string,&value) == 2) 
         {
            strcpy(YLabel.PSFont,string);
            YLabel.PSSize = value;
         }

      /* Tooltype: Key=<font> <size>                  */
      if((valptr = FindToolType(DiskObj->do_ToolTypes,"Key")) != NULL)
         if(sscanf(valptr,"%s %lf",string,&value) == 2) 
         {
            strcpy(Defaults.KeyPSFont,string);
            Defaults.KeyPSSize = value;
         }

      /* Tooltype: ExtraLabel=<font> <size>           */
      if((valptr = FindToolType(DiskObj->do_ToolTypes,"ExtraLabel")) != NULL)
         if(sscanf(valptr,"%s %lf",string,&value) == 2) 
         {
            strcpy(Defaults.LabelPSFont,string);
            Defaults.LabelPSSize = value;
         }

      /* Tooltype: Hatching=ON|OFF                    */
      if(MatchToolValue(FindToolType(DiskObj->do_ToolTypes,"Hatching"),"ON"))
         output.hatching = TRUE;
      if(MatchToolValue(FindToolType(DiskObj->do_ToolTypes,"Hatching"),"OFF"))
         output.hatching = FALSE;

      /* Tooltype: HatchControl=<thickness> <spacing> */
      if((valptr = FindToolType(DiskObj->do_ToolTypes,"HatchControl")) != NULL)
         if(sscanf(valptr,"%lf %lf",&value,&value2) == 2) 
         {
            output.hatchthick = value;
            output.hatchspace = value2;
         }

      /* Tooltype: Pen0=<R> <G> <B>                   */
      if((valptr = FindToolType(DiskObj->do_ToolTypes,"Pen0")) != NULL)
         if(sscanf(valptr,"%d %d %d",&ival1,&ival2,&ival3) == 3) 
         {
            ival1 = RANGECHECK(ival1,0,15);
            ival2 = RANGECHECK(ival2,0,15);
            ival3 = RANGECHECK(ival3,0,15);
            SetRGB4(&MyScreen->ViewPort,0,(UBYTE)ival1,(UBYTE)ival2,(UBYTE)ival3);
            redowindows = TRUE;
         }

      /* Tooltype: Pen1=<R> <G> <B>                   */
      if((valptr = FindToolType(DiskObj->do_ToolTypes,"Pen1")) != NULL)
         if(sscanf(valptr,"%d %d %d",&ival1,&ival2,&ival3) == 3) 
         {
            ival1 = RANGECHECK(ival1,0,15);
            ival2 = RANGECHECK(ival2,0,15);
            ival3 = RANGECHECK(ival3,0,15);
            SetRGB4(&MyScreen->ViewPort,1,(UBYTE)ival1,(UBYTE)ival2,(UBYTE)ival3);
            redowindows = TRUE;
         }

      /* Tooltype: Pen2=<R> <G> <B>                   */
      if((valptr = FindToolType(DiskObj->do_ToolTypes,"Pen2")) != NULL)
         if(sscanf(valptr,"%d %d %d",&ival1,&ival2,&ival3) == 3) 
         {
            ival1 = RANGECHECK(ival1,0,15);
            ival2 = RANGECHECK(ival2,0,15);
            ival3 = RANGECHECK(ival3,0,15);
            SetRGB4(&MyScreen->ViewPort,2,(UBYTE)ival1,(UBYTE)ival2,(UBYTE)ival3);
            redowindows = TRUE;
         }

      /* Tooltype: Pen3=<R> <G> <B>                   */
      if((valptr = FindToolType(DiskObj->do_ToolTypes,"Pen3")) != NULL)
         if(sscanf(valptr,"%d %d %d",&ival1,&ival2,&ival3) == 3) 
         {
            ival1 = RANGECHECK(ival1,0,15);
            ival2 = RANGECHECK(ival2,0,15);
            ival3 = RANGECHECK(ival3,0,15);
            SetRGB4(&MyScreen->ViewPort,3,(UBYTE)ival1,(UBYTE)ival2,(UBYTE)ival3);
            redowindows = TRUE;
         }

      /* Tooltype: DIR=<directory>                    */
      if((valptr = FindToolType(DiskObj->do_ToolTypes,"DIR")) != NULL)
         strcpy(Defaults.directory,valptr);

      /* Tooltype: NOSHANGHAI                         */
      if((valptr = FindToolType(DiskObj->do_ToolTypes,"NOSHANGHAI")) != NULL)
         display.shanghai = FALSE;

      /* Tooltype: AXISBOUNDS                         */
      if((valptr = FindToolType(DiskObj->do_ToolTypes,"AXISBOUNDS")) != NULL)
         output.fixbounds = FALSE;

      FreeDiskObject(DiskObj);

/*
//      if(redowindows)
//      {
//         FreeAllGadgets();
//         BuildAllWindows();
//      }
*/
   }
   return(0);
}

/**************************************************************************/
/*>GetScreenSizes(int *ScrHeight, int *ScrWidth)
   ---------------------------------------------
   This routine gets the screen sizes from the WorkBench and returns
   interlaced value if the WB was not interlaced.
   01.07.92 Original based on code from MoG.
*/
int GetScreenSizes(int *ScrHeight,
                   int *ScrWidth)
{
   struct Screen ScreenBuffer;
   
   GetScreenData(&ScreenBuffer,sizeof(struct Screen), WBENCHSCREEN, NULL);

   /* Get the height of the WB screen */
   *ScrHeight     = ScreenBuffer.Height;

   /* If it wasn't interlace, make it so */
   if(*ScrHeight < 300) (*ScrHeight) *= 2;
   
   /* Now get the width; V1.3 returns this as 0 */
   *ScrWidth = ScreenBuffer.Width;
   if(*ScrWidth == 0)   (*ScrWidth)   = 640;
   
   return(0);
}

/**************************************************************************/
/*>UpdateChecks(void)
   ------------------
   Ensures that the menu check marks match the actual status of the
   appropriate flags.
   24.07.92 Original
   13.08.92 Added correct style ticking (if style reselected).
   09.09.92 Added regression, fourier and rexxfit
*/
int UpdateChecks(void)
{
   if(graph.logx)          Check(MenuLogX);
   else                    Uncheck(MenuLogX);

   if(graph.logy)          Check(MenuLogY);
   else                    Uncheck(MenuLogY);
   
   if(graph.errors)        Check(MenuErrors);
   else                    Uncheck(MenuErrors);
   
   if(graph.boxed)         Check(MenuBoxed);
   else                    Uncheck(MenuBoxed);
   
   if(graph.grid)          Check(MenuGrid);
   else                    Uncheck(MenuGrid);

   if(graph.fzero)         Check(MenuFZero);
   else                    Uncheck(MenuFZero);
   
   if(rexx.debug)          Check(MenuDebRexx);
   else                    Uncheck(MenuDebRexx);

   if(fitting.robust)      Check(MenuRobust);
   else                    Uncheck(MenuRobust);
   
   if(fitting.regression)  Check(MenuRegress);
   else                    Uncheck(MenuRegress);
   
   if(fitting.fourier)     Check(MenuFourier);
   else                    Uncheck(MenuFourier);
   
   if(fitting.rexx)        Check(MenuRexxFit);
   else                    Uncheck(MenuRexxFit);

   Uncheck(MenuXY);
   Uncheck(MenuScatter);
   Uncheck(MenuBar);
   Uncheck(MenuPie);
   
   switch(graph.style)
   {
      case STYLE_LINE:     Check(MenuXY);       break;
      case STYLE_SCATTER:  Check(MenuScatter);  break;
      case STYLE_BAR:      Check(MenuBar);      break;
      case STYLE_PIE:      Check(MenuPie);      break;
      default:                                  break;
   }

   return(0);
}
