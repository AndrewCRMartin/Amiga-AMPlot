/***************************************************************************

   Program:
   File:       STSAutoRequest.c

   Version:    V1.1
   Date:       31.10.91
   Function:   Display a requester, like AutoRequest, but looks nicer
               under V1.3;
   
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

****************************************************************************

   Description:
   ============
   Autorequest looks fine under V2.0, but looks crap under V1.3 on a 
   custom screen. This routine will display a pretty version under V1.3.
   
   
   N.B. This is *not* the new version from STSLib which requires other
   STSLib functions.

****************************************************************************

   Usage:
   ======
   Used exactly as AutoRequest()

   Assumes IntuitionBase is defined as an extern

****************************************************************************

   Revision History:
   =================
   V1.1  28.05.92    Static'd. N.B. This is still not the new version
   from STSLib

***************************************************************************/
#include <string.h>

#include <exec/types.h>
#include <intuition/intuition.h>
#include <intuition/intuitionbase.h>
#include <proto/all.h>

/**************************************************************************/
extern struct IntuitionBase *IntuitionBase;

/**************************************************************************/
static SHORT OKBorderVectors[] = {
   0,0,
   0,0,
   0,0,
   0,0,
   0,0
};
static SHORT CANCELBorderVectors[] = {
   0,0,
   0,0,
   0,0,
   0,0,
   0,0
};
static SHORT IntBorderVectors[] = {
   0,0,
   0,0,
   0,0,
   0,0,
   0,0
};
static struct Border OKBorder = {
   -1,-1,                  /* XY origin relative to container TopLeft */
   1,0,JAM1,               /* front pen, back pen and drawmode */
   5,                      /* number of XY vectors */
   OKBorderVectors,        /* pointer to XY vectors */
   NULL                    /* next border in list */
};
static struct Border CANCELBorder = {
   -1,-1,                  /* XY origin relative to container TopLeft */
   1,0,JAM1,               /* front pen, back pen and drawmode */
   5,                      /* number of XY vectors */
   CANCELBorderVectors,    /* pointer to XY vectors */
   NULL                    /* next border in list */
};
static struct Border IntBorder = {
   -1,-1,                  /* XY origin relative to container TopLeft */
   1,0,JAM1,               /* front pen, back pen and drawmode */
   5,                      /* number of XY vectors */
   IntBorderVectors,       /* pointer to XY vectors */
   NULL                    /* next border in list */
};
static struct Gadget GadgetCANCEL = {
   NULL,                   /* next gadget */
   0,0,                    /* origin XY of hit box relative to window TopLeft */
   0,0,                    /* hit box width and height */
   NULL,                   /* gadget flags */
   RELVERIFY,              /* activation flags */
   BOOLGADGET,             /* gadget type flags */
   (APTR)&CANCELBorder,    /* gadget border or image to be rendered */
   NULL,                   /* alternate imagery for selection */
   NULL,                   /* first IntuiText structure */
   NULL,                   /* gadget mutual-exclude long word */
   NULL,                   /* SpecialInfo structure */
   NULL,                   /* user-definable data */
   NULL                    /* pointer to user-definable data */
};
static struct Gadget GadgetOK = {
   &GadgetCANCEL,          /* next gadget */
   0,0,                    /* origin XY of hit box relative to window TopLeft */
   0,0,                    /* hit box width and height */
   NULL,                   /* gadget flags */
   RELVERIFY,              /* activation flags */
   BOOLGADGET,             /* gadget type flags */
   (APTR)&OKBorder,        /* gadget border or image to be rendered */
   NULL,                   /* alternate imagery for selection */
   NULL,                   /* first IntuiText structure */
   NULL,                   /* gadget mutual-exclude long word */
   NULL,                   /* SpecialInfo structure */
   NULL,                   /* user-definable data */
   NULL                    /* pointer to user-definable data */
};

/**************************************************************************/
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
   struct IntuiText  *p;

   /* Variables for IDCMP handling */
   struct   IntuiMessage *message;
   ULONG    Signals;
   ULONG    MIClass;
   USHORT   MICode;
   APTR     MIAddress;
   
   int      textwidth,
            textheight,
            xmax,
            ymax;
   
   if(IntuitionBase->LibNode.lib_Version >= 36)
   {
      return(AutoRequest(wind,itext,oktext,canceltext,posflags,negflags,xsize,ysize));
   }
   else
   {
/*
//      textwidth = wind->RPort->TxWidth;
//      textheight = wind->RPort->TxHeight;
*/
      textwidth  = 8;
      textheight = 8;

      /* Set up OKBorderVectors */
      xmax = 2*(oktext->LeftEdge) + strlen(oktext->IText) * textwidth;
      ymax = 2*(oktext->TopEdge)  + textheight;
      OKBorderVectors[2] = OKBorderVectors[4] = xmax;
      OKBorderVectors[5] = OKBorderVectors[7] = ymax;
      GadgetOK.LeftEdge = 10;
      GadgetOK.TopEdge  = ysize - ymax - 8;
      GadgetOK.Width    = xmax;
      GadgetOK.Height   = ymax;
      GadgetOK.GadgetText    = oktext;
      
      /* Set up CANCELBorderVectors */
      xmax = 2*(canceltext->LeftEdge) + strlen(canceltext->IText) * textwidth;
      ymax = 2*(canceltext->TopEdge)  + textheight;
      CANCELBorderVectors[2] = CANCELBorderVectors[4] = xmax;
      CANCELBorderVectors[5] = CANCELBorderVectors[7] = ymax;
      GadgetCANCEL.LeftEdge = xsize - xmax + 50;
      GadgetCANCEL.TopEdge  = ysize - ymax - 8;
      GadgetCANCEL.Width    = xmax;
      GadgetCANCEL.Height   = ymax;
      GadgetCANCEL.GadgetText    = canceltext;

      /* Change the text pens */
      for(p=oktext; p; p=p->NextText)
         p->FrontPen = 1;
      for(p=canceltext; p; p=p->NextText)
         p->FrontPen = 1;
      for(p=itext; p; p=p->NextText)
         p->FrontPen = 1;
      
      /* Set up internal border */
      IntBorderVectors[2] = xsize+40;
      IntBorderVectors[4] = xsize+40;
      IntBorderVectors[5] = ysize-50;
      IntBorderVectors[7] = ysize-50;

      /* Create our NewWindow structure */
      ReqNewWindow.LeftEdge      = 0;
      ReqNewWindow.TopEdge       = 0;
      ReqNewWindow.Width         = xsize + 60;
      ReqNewWindow.Height        = ysize;
      ReqNewWindow.DetailPen     = 0;
      ReqNewWindow.BlockPen      = 1;
      ReqNewWindow.IDCMPFlags    = GADGETUP;
      ReqNewWindow.Flags         = WINDOWDRAG+WINDOWDEPTH+ACTIVATE+NOCAREREFRESH;
      ReqNewWindow.FirstGadget   = &GadgetOK;
      ReqNewWindow.CheckMark     = NULL;
      ReqNewWindow.Title         = wind->Title;
      ReqNewWindow.Screen        = wind->WScreen;
      ReqNewWindow.BitMap        = NULL;
      ReqNewWindow.MinWidth      = xsize;
      ReqNewWindow.MinHeight     = ysize;
      ReqNewWindow.MaxWidth      = xsize;
      ReqNewWindow.MaxHeight     = ysize;
/* This code seems to work under V2.0, but not under V1.3
// What we need is code to find out if this screen is the Workbench
//      if(wind->WScreen->Flags & WBENCHSCREEN)
//         ReqNewWindow.Type       = WBENCHSCREEN;
//      else
*/
         ReqNewWindow.Type       = CUSTOMSCREEN;
         
      /* Open this window */
      if(ReqWindow = (struct Window *)OpenWindow(&ReqNewWindow))
      {
         /* Display the text */
         PrintIText(ReqWindow->RPort, itext, 30, 15);
         /* Draw the internal border */
         DrawBorder(ReqWindow->RPort, &IntBorder, 10, 20);
         
         /* Wait for messages from window */
         Signals = Wait(1<<ReqWindow->UserPort->mp_SigBit);
         /* Handle messages from the window */
         while (message = (struct IntuiMessage *)
            GetMsg(ReqWindow->UserPort))
         {
            MIClass   = message->Class;
            MICode    = message->Code;
            MIAddress = message->IAddress;
            
   
            ReplyMsg((struct Message *)message);
   
            if(MIClass == GADGETUP)
            {
               if(MIAddress == (APTR)&GadgetOK)
               {
                  CloseWindow(ReqWindow);
                  return(1);
               }
               else
               {
                  CloseWindow(ReqWindow);
                  return(0);
               }
            }
         }
      }
      else
      {
         /* We weren't able to open the window so we should do an alert... */
         ;
      }
   }
   return(1);
}

