/***************************************************************************

   Program:    
   File:       Border3D.c
   
   Version:    V1.1
   Date:       31.10.91
   Function:   Routines to draw 3D borders round gadgets, etc.
   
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

   This program is not in the public domain, but it may be freely copied
   and distributed for no charge providing this header is included.
   The code may be modified as required, but any modifications must be
   documented so that the person responsible can be identified. If someone
   else breaks this code, I don't want to be blamed for code that does not
   work! The code may not be sold commercially without prior permission from
   the author, although it may be given away free with commercial products,
   providing it is made clear that this program is free and that the source
   code is provided with the program.

****************************************************************************

   Description:
   ============
   These routines draw 3D style borders around gadgets, etc.
   
>>>   Note that WBBorder() and WBDBorder() assume that IntuitionBase has <<<
>>>   been defined externally.                                           <<<

****************************************************************************

   Usage:
   ======
   WBBorder(rp,x,y,xsize,ysize)
   Input:   struct RastPort   *rp      Pointer to rastport in which border
                                       is to be drawn
            int               x        X-position
            int               y        Y-position
            int               xsize    X-size
            int               ysize    Y-position
   Draws a 3D style raised border. The position and size should be
   identical to the dimensions of the enclosed gadget. Colours are
   selected based on the default workbench colours for V1.3 or V2.0


   WBDBorder(rp,x,y,xsize,ysize)
   Input:   struct RastPort   *rp      Pointer to rastport in which border
                                       is to be drawn
            int               x        X-position
            int               y        Y-position
            int               xsize    X-size
            int               ysize    Y-position
   Draws a 3D style double outline border. The position and size should be
   identical to the dimensions of the enclosed gadget. Colours are
   selected based on the default workbench colours for V1.3 or V2.0


   Border3D(rp,x,y,xsize,ysize,tlpen,brpen)
   Input:   struct RastPort   *rp      Pointer to rastport in which border
                                       is to be drawn
            int               x        X-position
            int               y        Y-position
            int               xsize    X-size
            int               ysize    Y-position
            int               tlpen    Top-left pen
            int               brpen    Bottom-right pen
   Draws a 3D style raised border. The position and size should be
   identical to the dimensions of the enclosed gadget. 


   DBorder3D(rp,x,y,xsize,ysize,tlpen,brpen)
   Input:   struct RastPort   *rp      Pointer to rastport in which border
                                       is to be drawn
            int               x        X-position
            int               y        Y-position
            int               xsize    X-size
            int               ysize    Y-position
            int               tlpen    Top-left pen
            int               brpen    Bottom-right pen
   Draws a 3D style double outline border. The position and size should be
   identical to the dimensions of the enclosed gadget. 

****************************************************************************

   Revision History:
   =================
   V1.1  28.05.92    Static'd
   11.12.26 Function definitions in ANSI style: return types given (int
            where there was none), parameters declared in the list

***************************************************************************/
#include <exec/types.h>
#include <intuition/intuition.h>
#include <intuition/intuitionbase.h>
#include <proto/intuition.h>

#include "M:AmigaSupp.h"

/**************************************************************************/
extern struct IntuitionBase *IntuitionBase;

/**************************************************************************/
/* Structures for the borders
*/
static SHORT Border3D_1Vecs[] = {
   0,0,
   0,0,
   0,0,
   0,0,
   0,0
};
static SHORT Border3D_2Vecs[] = {
   0,0,
   0,0,
   0,0,
   0,0,
   0,0
};
static SHORT Border3D_3Vecs[] = {
   0,0,
   0,0,
   0,0,
   0,0,
   0,0
};
static SHORT Border3D_4Vecs[] = {
   0,0,
   0,0,
   0,0,
   0,0,
   0,0
};
static struct Border Border3D_4 = {
   -1,-1,                  /* XY origin relative to container TopLeft */
   2,0,JAM1,               /* front pen, back pen and drawmode */
   5,                      /* number of XY vectors */
   Border3D_4Vecs,         /* pointer to XY vectors */
   NULL                    /* next border in list */
};
static struct Border Border3D_3 = {
   -1,-1,                  /* XY origin relative to container TopLeft */
   1,0,JAM1,               /* front pen, back pen and drawmode */
   5,                      /* number of XY vectors */
   Border3D_3Vecs,         /* pointer to XY vectors */
   &Border3D_4             /* next border in list */
};
static struct Border Border3D_2 = {
   -1,-1,                  /* XY origin relative to container TopLeft */
   1,0,JAM1,               /* front pen, back pen and drawmode */
   5,                      /* number of XY vectors */
   Border3D_2Vecs,         /* pointer to XY vectors */
   &Border3D_3             /* next border in list */
};
static struct Border Border3D_1 = {
   -1,-1,                  /* XY origin relative to container TopLeft */
   2,0,JAM1,               /* front pen, back pen and drawmode */
   5,                      /* number of XY vectors */
   Border3D_1Vecs,         /* pointer to XY vectors */
   &Border3D_2             /* next border in list */
};

/**************************************************************************/
int WBBorder(struct RastPort *rp,
             int x,
             int y,
             int xsize,
             int ysize)
{
   if(IntuitionBase->LibNode.lib_Version >= 36)
      Border3D(rp,x,y,xsize,ysize,2,1);
   else
      Border3D(rp,x,y,xsize,ysize,1,2);
   
   return(0);
}

/**************************************************************************/
int WBDBorder(struct RastPort *rp,
              int x,
              int y,
              int xsize,
              int ysize)
{
   if(IntuitionBase->LibNode.lib_Version >= 36)
      DBorder3D(rp,x,y,xsize,ysize,2,1);
   else
      DBorder3D(rp,x,y,xsize,ysize,1,2);
   
   return(0);
}


/**************************************************************************/
int DBorder3D(struct RastPort *rp,
              int x,
              int y,
              int xsize,
              int ysize,
              int tlpen,
              int brpen)
{
   /* Correct the sizes */
   xsize++;
   ysize++;

   /* Set the pens */
   Border3D_1.FrontPen = tlpen;
   Border3D_2.FrontPen = brpen;
   Border3D_3.FrontPen = brpen;
   Border3D_4.FrontPen = tlpen;

   /* Set up border vectors */
   Border3D_1Vecs[0] = 0;
   Border3D_1Vecs[1] = ysize;
   Border3D_1Vecs[2] = xsize;
   Border3D_1Vecs[3] = ysize;
   Border3D_1Vecs[4] = xsize;
   Border3D_1Vecs[5] = 1;
   Border3D_1Vecs[6] = xsize+1;
   Border3D_1Vecs[7] = 0;
   Border3D_1Vecs[8] = xsize+1;
   Border3D_1Vecs[9] = ysize;
   
   Border3D_2Vecs[0] = xsize;
   Border3D_2Vecs[1] = 0;
   Border3D_2Vecs[2] = 0;
   Border3D_2Vecs[3] = 0;
   Border3D_2Vecs[4] = 0;
   Border3D_2Vecs[5] = ysize-1;
   Border3D_2Vecs[6] = -1;
   Border3D_2Vecs[7] = ysize;
   Border3D_2Vecs[8] = -1;
   Border3D_2Vecs[9] = 0;
   
   Border3D_3Vecs[0] = -2;
   Border3D_3Vecs[1] = ysize+1;
   Border3D_3Vecs[2] = xsize+2;
   Border3D_3Vecs[3] = ysize+1;
   Border3D_3Vecs[4] = xsize+2;
   Border3D_3Vecs[5] = 0;
   Border3D_3Vecs[6] = xsize+3;
   Border3D_3Vecs[7] = -1;
   Border3D_3Vecs[8] = xsize+3;
   Border3D_3Vecs[9] = ysize+1;
   
   Border3D_4Vecs[0] = xsize+2;
   Border3D_4Vecs[1] = -1;
   Border3D_4Vecs[2] = -2;
   Border3D_4Vecs[3] = -1;
   Border3D_4Vecs[4] = -2;
   Border3D_4Vecs[5] = ysize;
   Border3D_4Vecs[6] = -3;
   Border3D_4Vecs[7] = ysize+1;
   Border3D_4Vecs[8] = -3;
   Border3D_4Vecs[9] = -1;
   

   DrawBorder(rp,&Border3D_1,x,y);
   
   return(0);
}
/**************************************************************************/
int Border3D(struct RastPort *rp,
             int x,
             int y,
             int xsize,
             int ysize,
             int tlpen,
             int brpen)
{
   /* Correct the sizes */
   xsize++;
   ysize++;

   Border3D_3.FrontPen = tlpen;
   Border3D_4.FrontPen = brpen;

   Border3D_3Vecs[0] = xsize;
   Border3D_3Vecs[1] = 0;
   Border3D_3Vecs[2] = 0;
   Border3D_3Vecs[3] = 0;
   Border3D_3Vecs[4] = 0;
   Border3D_3Vecs[5] = ysize-1;
   Border3D_3Vecs[6] = -1;
   Border3D_3Vecs[7] = ysize;
   Border3D_3Vecs[8] = -1;
   Border3D_3Vecs[9] = 0;
   
   Border3D_4Vecs[0] = 0;
   Border3D_4Vecs[1] = ysize;
   Border3D_4Vecs[2] = xsize;
   Border3D_4Vecs[3] = ysize;
   Border3D_4Vecs[4] = xsize;
   Border3D_4Vecs[5] = 1;
   Border3D_4Vecs[6] = xsize+1;
   Border3D_4Vecs[7] = 0;
   Border3D_4Vecs[8] = xsize+1;
   Border3D_4Vecs[9] = ysize;

   DrawBorder(rp,&Border3D_3,x,y);

   return(0);
}
