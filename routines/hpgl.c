/***************************************************************************

   Program:    MoG
   File:       HPGL.c
   
   Version:    V1.1FPU
   Date:       25.03.91
   Function:   HPGL plotting support commands
   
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

****************************************************************************

   Usage:
   ======

****************************************************************************

   Revision History:
   =================
   V1.1  28.05.92    ANSIed

Added PSMark for MoG
   11.12.26 Function definitions in ANSI style: return types given (int
            where there was none), parameters declared in the list

***************************************************************************/
#define HPGL_MAIN 1

#ifdef FPU
#include <m68881.h>
#endif

#include <string.h>
#include <stdio.h>
#include <dos/dosextens.h>
#include "mylib:hpgl.h"
#include "mylib:ps.h"

#include "MyLib:MyIO.h"

/**************************************************************************/
/*
   Initialise an HPGL plot
*/
int HPGLInit(void)
{
   char buffer[80];
   

   sprintf(buffer,"IN; IP250,250,%d,%d;\n",(int)(PSxpicsize*1024)+250,
                                       (int)(PSypicsize*1024)+250);
   myputs(HPGLFile,buffer);

   sprintf(buffer,"SC0,10000,0,10000;DT\\;\n");
   myputs(HPGLFile,buffer);

   return(0);
}
/**************************************************************************/
/*
   Select a Pen
*/
int HPGLPen(int num)
{
   char buffer[80];
   
   sprintf(buffer,"SP%1d;\n",num);
   myputs(HPGLFile,buffer);

   return(0);
}
/**************************************************************************/
/*
   Move on HPGL plot
*/
int HPGLMove(double x,
             double y)
{
   char buffer[80];
   
   sprintf(buffer,"PU;PA%d, %d;\n", (int)(10000*x),(int)(10000*y));
   myputs(HPGLFile,buffer);

   return(0);
}
/**************************************************************************/
/*
   Draw on HPGL plot
*/
int HPGLDraw(double x,
             double y)
{
   char buffer[80];
   
   sprintf(buffer,"PD;PA%d, %d;\n",(int)(10000*x),(int)(10000*y));
   myputs(HPGLFile,buffer);

   return(0);
}
/**************************************************************************/
/*
   Write text on HPGL plot
*/
int HPGLLText(double x,
              double y,
              char  *string)
{
   char buffer[80];
   
   sprintf(buffer,"PU;PA%d, %d;LB%s\\;\n", (int)(10000*x)+25,(int)(10000*y)+25,string);
   myputs(HPGLFile,buffer);

   return(0);
}
/**************************************************************************/
/*
   Set font for HPGL plot
*/
int HPGLFont(int font,
             int size)
{
   char buffer[80];
   double width,height;
   
   height = (double)size * 10000 * 2.54 / (1.5 * 72.0 * PSxpicsize * 1024);
   width  = (double)size * 20000 * 2.54 / (6.0 * 72.0 * PSxpicsize * 1024);
   
   sprintf(buffer,"CA%-2d;SI%5.3lf, %5.3lf;\n",font,width,height);
   myputs(HPGLFile,buffer);

   return(0);
}

/***************************************************************************/
/*>HPGLMark(double x, double y, double size)
   --------------------------------------
   08.12.92 Original based on PSMark()
*/
int HPGLCross(double x, 
              double y, 
              double size)
{
   char     buffer[160];
   int      xpos,
            ypos,
            xpltsize,
            ypltsize;
       
   xpos     = (int)(10000.0 * x);
   ypos     = (int)(10000.0 * y);
   size    /= 4.0;
   xpltsize = (int)((size * 10000.0) / (72.0 * PSxpicsize));
   ypltsize = (int)((size * 10000.0) / (72.0 * PSypicsize));

   sprintf(buffer,"PU;PA%d,%d;PD;PA%d,%d;PU;PA%d,%d;PD;PA%d,%d;\n",
           xpos-xpltsize,ypos-ypltsize,xpos+xpltsize,ypos+ypltsize,
           xpos-xpltsize,ypos+ypltsize,xpos+xpltsize,ypos-ypltsize);
   myputs(HPGLFile,buffer);

   return(0);
}

