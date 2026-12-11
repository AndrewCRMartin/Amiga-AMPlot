/***************************************************************************

   Program:    
   File:       PSRoutines.c
   
   Version:    V1.9AMIGAFPU
   Date:       22.11.90
   Function:   PostScript Routines
   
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
      These routines supply rudimentry PostScript support with
      simple commands from C.
      You should #include "PS.h" in your program and assign
      values to the global variables PSxpicsize,PSypicsize,PSxoffset
      and PSyoffset. All these values are in inches. Your plot should
      then run between 0.0 and 1.0 (you need to look after scaling
      to fit within these boundaries yourself).

****************************************************************************

   Usage:
   ======
      Expects the following globals to be set:
      1. An Amiga FileHandle:       PSFile.
      2. A global flag:             EPSF

      You should start, having opened your PostScript output file
      with a call to PSInit which will set up the scaling and other
      routines within the PostScript program.

      Functions then available are:
      PSCross(X,Y,size)          Draws a cross of size at X,Y
      PSMove(X,Y)                Move to X,Y
      PSDraw(X,Y)                Draw to X,Y
      PSDrawRel(X,Y)             Draw X,Y in relative units
                                        (measured in points)
      PSStroke()                 Actually draw what you've just done
                                        onto the paper
      PSFont(fontname,size)      Select font and pointsize
      PSRText(X,Y,label)         Right justify text
      PSLText(X,Y,label)         Left justify text
      PSCTText(X,Y,Offset,label) Centre bottom justify text
      PSCBText(X,Y,Offset,label) Centre top justify text
      PSSetDash(linepatt)        Set dashed lines
      PSClearDash()              Clear dashed lines
      PSThick(thickness)         Set line thickness
      PSEnd()                    End of page

****************************************************************************

   Revision History:
   =================
      V1.1    05.09.90
      Modified PSFont() to accept abbreviation of Times for
      Times-Roman, added size parameter to PSCross(),
      added xscale and yscale definitions to PSInit(),
      added PSThick()
      added linepatt parameter to PSSetDash()

      V1.2    28.09.90
      Changed PSInit() to define circle procedure
      Added:
      PSBox(X,Y,size)            Draws a box
      PSFillBox(X,Y,size)        Draws a filled box
      PSCircle(X,Y,size)         Draws a circle
      PSFillCircle(X,Y,size)     Draws a filled circle
      PSDiamond(X,Y,size)        Draws a diamond
      PSFillDiamond(X,Y,size)    Draws a filled diamond

      V1.2.1  04.09.90
      Modified Box and Diamond procedures to use closepath.      

      V1.3    18.10.90
      Added:
      PSLTText(X,Y,label)        Left top justfy text
      PSRTText(X,Y,label)        Right top justfy text
      
      V1.3    19.10.90
      Added:
      PSLText2(X1,X,Y1,Y,scale,label)  As original versions, but
      PSRText2(X1,X,Y1,Y,scale,label)  specify the scaling to be
      PSLTText2(X1,X,Y1,Y,scale,label) used (xscale or yscale) and
      PSRTText2(X1,X,Y1,Y,scale,label) an offset scaled position
      
      V1.5AMIGA    13.11.90
      Amiga specific version.
      Now removed PSFile from all the routine calls.
      Expects an Amiga FileHandle called PSFile & uses global PS_pbuf.
      Also added correct commenting to PSInit and PSEnd.
      Expects a global flag EPSF for handling EPSF output.
      Added correctcase() routine;

      V1.6AMIGA    22.11.90
      Fixed PSLText() back to match bottom of text rather than middle.
      PSRText() works as before for Y-axis labels. This _must_
      all be rationalised properly...
      
      V1.7AMIGA    06.02.91
      PSInit() now requires the filename to be passed to go into the
      preamble

      V1.8AMIGA    25.02.91
      PSInit() now also requires a string for the creator line of the 
      preamble to be passed.
      
      V1.9AMIGA    26.02.91
      PSInit() now also requires offsets for EPSF.
   11.12.26 Function definitions in ANSI style: return types given (int
            where there was none), parameters declared in the list

***************************************************************************/
#define PSMAIN 1

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <math.h>
#include <time.h>

#ifdef FPU
#include <m68881.h>
#endif

#include "mylib:ps.h"
#include "mylib:MyIO.h"
#include "mylib:general.h"

static char PS_pbuf[80];

/***************************************************************************/
int PSInit(char  *FName,
           char  *creator,
           double EPSFxoff,
           double EPSFyoff)
{
   struct tm *time_struc;
   long   time_value;
   
   /* Header information */
   if(EPSF)
      myputs(PSFile,"%!PS-Adobe-2.0 EPSF-1.2\n");
   else
      myputs(PSFile,"%!PS-Adobe-2.0\n");
   myputs(PSFile,"%%Creator: ");
   myputs(PSFile,creator);
   myputs(PSFile,"\n");
   myputs(PSFile,"%%For: (Amiga)\n");
   sprintf(PS_pbuf,"%%%%Title: (%s)\n",FName);
   myputs(PSFile,PS_pbuf);
   time(&time_value);
   time_struc = localtime(&time_value);
   sprintf(PS_pbuf,"%%%%CreationDate: %s",asctime(time_struc));
   myputs(PSFile,PS_pbuf);
   myputs(PSFile,"%%Pages: 1\n");
   if(EPSF)
   {
      sprintf(PS_pbuf,"%%%%BoundingBox: 0 0 %d %d\n",
              (int)(EPSFxoff/72)+(int)(PSxpicsize * 72),
              (int)(EPSFyoff/72)+(int)(PSypicsize * 72));
      myputs(PSFile,PS_pbuf);
   }

   myputs(PSFile,"%%DocumentFonts: atend\n");
   
   myputs(PSFile,"%%EndComments\n");
   
   myputs(PSFile,"%%---------------Prologue-----------------\n");
   
   sprintf(PS_pbuf,"/xpicsize %7.4lf def\n",PSxpicsize);
   myputs(PSFile,PS_pbuf);
   sprintf(PS_pbuf,"/ypicsize %7.4lf def\n",PSypicsize);
   myputs(PSFile,PS_pbuf);
   if(EPSF)
   {
      sprintf(PS_pbuf,"/xoffset %5.3lf def\n",EPSFxoff);
      myputs(PSFile,PS_pbuf);
      sprintf(PS_pbuf,"/yoffset %5.3lf def\n",EPSFyoff);
      myputs(PSFile,PS_pbuf);
   }
   else
   {
      sprintf(PS_pbuf,"/xoffset %7.4lf def\n",PSxoffset);
      myputs(PSFile,PS_pbuf);
      sprintf(PS_pbuf,"/yoffset %7.4lf def\n",PSyoffset);
      myputs(PSFile,PS_pbuf);
   }
   sprintf(PS_pbuf,"/xscale { xpicsize 72 mul mul } def\n");
   myputs(PSFile,PS_pbuf);
   sprintf(PS_pbuf,"/yscale { ypicsize 72 mul mul } def\n");
   myputs(PSFile,PS_pbuf);
   sprintf(PS_pbuf,
      "/xunits { xscale xoffset 72 mul add } def\n");
   myputs(PSFile,PS_pbuf);
   sprintf(PS_pbuf,
      "/yunits { yscale yoffset 72 mul add } def\n");
   myputs(PSFile,PS_pbuf);

   /* This stuff is the RJust procedure */
   sprintf(PS_pbuf,"/rightJustifyText\n");
   myputs(PSFile,PS_pbuf);
   sprintf(PS_pbuf,"{  /RightColumn exch def\n");
   myputs(PSFile,PS_pbuf);
   sprintf(PS_pbuf,"   dup\n");
   myputs(PSFile,PS_pbuf);
   sprintf(PS_pbuf,"   stringwidth pop\n");
   myputs(PSFile,PS_pbuf);
   sprintf(PS_pbuf,"   RightColumn exch sub\n");
   myputs(PSFile,PS_pbuf);
   sprintf(PS_pbuf,"   Line moveto\n");
   myputs(PSFile,PS_pbuf);
   sprintf(PS_pbuf,"   show\n");
   myputs(PSFile,PS_pbuf);
   sprintf(PS_pbuf,"}  def\n");
   myputs(PSFile,PS_pbuf);

   /* The circle procedure */
   sprintf(PS_pbuf,"/circle\n");
   myputs(PSFile,PS_pbuf);
   sprintf(PS_pbuf,"{  0 360 arc\n");
   myputs(PSFile,PS_pbuf);
   sprintf(PS_pbuf,"}  def\n");
   myputs(PSFile,PS_pbuf);

   myputs(PSFile,"%%EndProlog\n");
   myputs(PSFile,"%%Page 1 1\n");
   myputs(PSFile,"%%---------------Script-----------------\n");

   
   return(0);
}

/***************************************************************************/
/*>PSCross(double X, double Y, double size)
   -------------------------------------
   Draws a cross of size at X,Y
   07.05.92 Removed scaling so size expressed in pt's
   23.06.92 Added UpdateLimits()
   30.06.92 Removed redundant sprintf()'s
   08.12.92 Quick version for MoG (double not double and removed 
            UpdateLimits()
*/
int PSCross(double X,
            double Y,
            double size)
{
   size /= 2.0;
   
   sprintf(PS_pbuf,"%7.4lf xunits %lf sub %7.4lf yunits %lf sub moveto\n",
           X,size,Y,size);
   myputs(PSFile,PS_pbuf);
   sprintf(PS_pbuf,"%7.4lf xunits %lf add %7.4lf yunits %lf add lineto\n",
           X,size,Y,size);
   myputs(PSFile,PS_pbuf);
   sprintf(PS_pbuf,"%7.4lf xunits %lf add %7.4lf yunits %lf sub moveto\n",
           X,size,Y,size);
   myputs(PSFile,PS_pbuf);
   sprintf(PS_pbuf,"%7.4lf xunits %lf sub %7.4lf yunits %lf add lineto\n",
           X,size,Y,size);
   myputs(PSFile,PS_pbuf);

   myputs(PSFile,"stroke\n");

   return(0);
}
       
/***************************************************************************/
int PSBox(double X,
          double Y,
          double size)
{
   size /= 2.0;
   
   sprintf(PS_pbuf,"newpath\n");
   myputs(PSFile,PS_pbuf);
   sprintf(PS_pbuf,"%7.4lf xunits %lf xscale sub %7.4lf yunits %lf xscale sub moveto\n",
           X,size,Y,size);
   myputs(PSFile,PS_pbuf);
   sprintf(PS_pbuf,"%7.4lf xunits %lf xscale sub %7.4lf yunits %lf xscale add lineto\n",
           X,size,Y,size);
   myputs(PSFile,PS_pbuf);
   sprintf(PS_pbuf,"%7.4lf xunits %lf xscale add %7.4lf yunits %lf xscale add lineto\n",
           X,size,Y,size);
   myputs(PSFile,PS_pbuf);
   sprintf(PS_pbuf,"%7.4lf xunits %lf xscale add %7.4lf yunits %lf xscale sub lineto\n",
           X,size,Y,size);
   myputs(PSFile,PS_pbuf);
   sprintf(PS_pbuf,"closepath\n");
   myputs(PSFile,PS_pbuf);
   sprintf(PS_pbuf,"stroke\n");
   myputs(PSFile,PS_pbuf);
   return(0);
}

/***************************************************************************/
int PSFillBox(double X,
              double Y,
              double size)
{
   size /= 2.0;
   
   sprintf(PS_pbuf,"newpath\n");
   myputs(PSFile,PS_pbuf);
   sprintf(PS_pbuf,"%7.4lf xunits %lf xscale sub %7.4lf yunits %lf xscale sub moveto\n",
           X,size,Y,size);
   myputs(PSFile,PS_pbuf);
   sprintf(PS_pbuf,"%7.4lf xunits %lf xscale sub %7.4lf yunits %lf xscale add lineto\n",
           X,size,Y,size);
   myputs(PSFile,PS_pbuf);
   sprintf(PS_pbuf,"%7.4lf xunits %lf xscale add %7.4lf yunits %lf xscale add lineto\n",
           X,size,Y,size);
   myputs(PSFile,PS_pbuf);
   sprintf(PS_pbuf,"%7.4lf xunits %lf xscale add %7.4lf yunits %lf xscale sub lineto\n",
           X,size,Y,size);
   myputs(PSFile,PS_pbuf);
   sprintf(PS_pbuf,"closepath\n");
   myputs(PSFile,PS_pbuf);
   sprintf(PS_pbuf,"0 setgray\nfill\n");
   myputs(PSFile,PS_pbuf);
   return(0);
}

/***************************************************************************/
int PSCircle(double X,
             double Y,
             double size)
{
   size /= 2.0;
   
   sprintf(PS_pbuf,"%7.4lf xunits %7.4lf yunits %7.4lf xscale circle\n",X,Y,size);
   myputs(PSFile,PS_pbuf);
   sprintf(PS_pbuf,"stroke\n");
   myputs(PSFile,PS_pbuf);
   return(0);
}

/***************************************************************************/
int PSFillCircle(double X,
                 double Y,
                 double size)
{
   size /= 2.0;
   
   sprintf(PS_pbuf,"%7.4lf xunits %7.4lf yunits %7.4lf xscale circle\n",X,Y,size);
   myputs(PSFile,PS_pbuf);
   sprintf(PS_pbuf,"0 setgray\nfill\n");
   myputs(PSFile,PS_pbuf);
   return(0);
}

/***************************************************************************/
int PSDiamond(double X,
              double Y,
              double size)
{
   size /= 2.0;
   
   sprintf(PS_pbuf,"newpath\n");
   myputs(PSFile,PS_pbuf);
   sprintf(PS_pbuf,"%7.4lf xunits %lf xscale sub %7.4lf yunits moveto\n",
           X,size,Y);
   myputs(PSFile,PS_pbuf);
   sprintf(PS_pbuf,"%7.4lf xunits %7.4lf yunits %lf xscale add lineto\n",
           X,Y,size);
   myputs(PSFile,PS_pbuf);
   sprintf(PS_pbuf,"%7.4lf xunits %lf xscale add %7.4lf yunits lineto\n",
           X,size,Y);
   myputs(PSFile,PS_pbuf);
   sprintf(PS_pbuf,"%7.4lf xunits %7.4lf yunits %lf xscale sub lineto\n",
           X,Y,size);
   myputs(PSFile,PS_pbuf);
   sprintf(PS_pbuf,"closepath\n");
   myputs(PSFile,PS_pbuf);
   sprintf(PS_pbuf,"stroke\n");
   myputs(PSFile,PS_pbuf);
   return(0);
}

/***************************************************************************/
int PSFillDiamond(double X,
                  double Y,
                  double size)
{
   size /= 2.0;
   
   sprintf(PS_pbuf,"newpath\n");
   myputs(PSFile,PS_pbuf);
   sprintf(PS_pbuf,"%7.4lf xunits %lf xscale sub %7.4lf yunits moveto\n",
           X,size,Y);
   myputs(PSFile,PS_pbuf);
   sprintf(PS_pbuf,"%7.4lf xunits %7.4lf yunits %lf xscale add lineto\n",
           X,Y,size);
   myputs(PSFile,PS_pbuf);
   sprintf(PS_pbuf,"%7.4lf xunits %lf xscale add %7.4lf yunits lineto\n",
           X,size,Y);
   myputs(PSFile,PS_pbuf);
   sprintf(PS_pbuf,"%7.4lf xunits %7.4lf yunits %lf xscale sub lineto\n",
           X,Y,size);
   myputs(PSFile,PS_pbuf);
   sprintf(PS_pbuf,"closepath\n");
   myputs(PSFile,PS_pbuf);
   sprintf(PS_pbuf,"0 setgray\nfill\n");
   myputs(PSFile,PS_pbuf);
   return(0);
}








/***************************************************************************/
int PSMove(double X,
           double Y)
{
   sprintf(PS_pbuf,"%7.4lf xunits %7.4lf yunits moveto\n",X,Y);
   myputs(PSFile,PS_pbuf);
   return(0);
}

/***************************************************************************/
int PSDraw(double X,
           double Y)
{
   sprintf(PS_pbuf,"%7.4lf xunits %7.4lf yunits lineto\n",X,Y);
   myputs(PSFile,PS_pbuf);
   return(0);
}

/***************************************************************************/
int PSDrawRel(double X,
              double Y)
{
   sprintf(PS_pbuf,"%7.4lf %7.4lf rlineto\n",X,Y);
   myputs(PSFile,PS_pbuf);
   return(0);
}

/***************************************************************************/
int PSStroke(void)
{
   sprintf(PS_pbuf,"stroke\n");
   myputs(PSFile,PS_pbuf);
   return(0);
}

/***************************************************************************/
int PSEnd(void)
{
   if(!EPSF)myputs(PSFile,"showpage\n");
   myputs(PSFile,"%%Trailer\n");

   return(0);
}

/***************************************************************************/
int PSRText(double X,
            double Y,
            char  *label)
{
   /* Define the current line */
   sprintf(PS_pbuf,"/Line %7.4lf yunits TextHeight 2 div sub 2 add def\n",Y);
   myputs(PSFile,PS_pbuf);
   /* Put the text into the file */
   sprintf(PS_pbuf,"(%s)\n",label);
   myputs(PSFile,PS_pbuf);
   /* Ask to Right Justify */
   sprintf(PS_pbuf,"%7.4lf xunits 4 sub rightJustifyText\n",X);
   myputs(PSFile,PS_pbuf);
   return(0);
}

#ifdef NEWVERSION
int PSRText(double X,
            double Y,
            char  *label)
{
   /* Define the current line */
   sprintf(PS_pbuf,"/Line %7.4lf yunits def\n",Y);
   myputs(PSFile,PS_pbuf);
   /* Put the text into the file */
   sprintf(PS_pbuf,"(%s)\n",label);
   myputs(PSFile,PS_pbuf);
   /* Ask to Right Justify */
   sprintf(PS_pbuf,"%7.4lf xunits 4 sub rightJustifyText\n",X);
   myputs(PSFile,PS_pbuf);
   return(0);
}
#endif

/***************************************************************************/
int PSRTText(double X,
             double Y,
             char  *label)
{
   /* Define the current line */
   sprintf(PS_pbuf,"/Line %7.4lf yunits TextHeight 2 div sub 2 add \
TextHeight sub def\n",Y);
   myputs(PSFile,PS_pbuf);
   /* Put the text into the file */
   sprintf(PS_pbuf,"(%s)\n",label);
   myputs(PSFile,PS_pbuf);
   /* Ask to Right Justify */
   sprintf(PS_pbuf,"%7.4lf xunits 4 sub rightJustifyText\n",X);
   myputs(PSFile,PS_pbuf);
   return(0);
}


/***************************************************************************/
#ifdef OLDVERSION
int PSLText(double X,
            double Y,
            char *label)
{
   /* Define the current line and position */
   sprintf(PS_pbuf,"%7.4lf xunits\n",X);
   myputs(PSFile,PS_pbuf);
   sprintf(PS_pbuf,"/Line %7.4lf yunits TextHeight 2 div sub 2 add def\n",Y);
   myputs(PSFile,PS_pbuf);
   sprintf(PS_pbuf,"Line moveto\n");
   myputs(PSFile,PS_pbuf);
   /* Put the text into the file and display */
   sprintf(PS_pbuf,"(%s) show\n",label);
   myputs(PSFile,PS_pbuf);
   return(0);
}
#endif

int PSLText(double X,
            double Y,
            char *label)
{
   /* Define the current line and position */
   sprintf(PS_pbuf,"%7.4lf xunits\n",X);
   myputs(PSFile,PS_pbuf);
   sprintf(PS_pbuf,"/Line %7.4lf yunits def\n",Y);
   myputs(PSFile,PS_pbuf);
   sprintf(PS_pbuf,"Line moveto\n");
   myputs(PSFile,PS_pbuf);
   /* Put the text into the file and display */
   sprintf(PS_pbuf,"(%s) show\n",label);
   myputs(PSFile,PS_pbuf);
   return(0);
}
   
/***************************************************************************/
int PSLTText(double X,
             double Y,
             char *label)
{
   /* Define the current line and position */
   sprintf(PS_pbuf,"%7.4lf xunits\n",X);
   myputs(PSFile,PS_pbuf);
   sprintf(PS_pbuf,"/Line %7.4lf yunits TextHeight 2 div sub 2 add \
TextHeight sub def\n",Y);
   myputs(PSFile,PS_pbuf);
   sprintf(PS_pbuf,"Line moveto\n");
   myputs(PSFile,PS_pbuf);
   /* Put the text into the file and display */
   sprintf(PS_pbuf,"(%s) show\n",label);
   myputs(PSFile,PS_pbuf);
   return(0);
}

/***************************************************************************/
int PSRText2(double X1,
             double X,
             double Y1,
             double Y,
             char  *scale,
             char  *label)
{
   /* Define the current line */
   sprintf(PS_pbuf,"/Line %7.4lf yunits %7.4lf %6s add TextHeight 2 div sub 7 \
add def\n",Y1,Y,scale);
   myputs(PSFile,PS_pbuf);
   /* Put the text into the file */
   sprintf(PS_pbuf,"(%s)\n",label);
   myputs(PSFile,PS_pbuf);
   /* Ask to Right Justify */
   sprintf(PS_pbuf,"%7.4lf xunits %7.4lf %6s add 4 sub rightJustifyText\n",
           X1,X,scale);
   myputs(PSFile,PS_pbuf);
   return(0);
}

/***************************************************************************/
int PSRTText2(double X1,
              double X,
              double Y1,
              double Y,
              char  *scale,
              char  *label)
{
   /* Define the current line */
   sprintf(PS_pbuf,"/Line %7.4lf yunits %7.4lf %6s add TextHeight 2 div sub 7 add \
TextHeight sub def\n",Y1,Y,scale);
   myputs(PSFile,PS_pbuf);
   /* Put the text into the file */
   sprintf(PS_pbuf,"(%s)\n",label);
   myputs(PSFile,PS_pbuf);
   /* Ask to Right Justify */
   sprintf(PS_pbuf,"%7.4lf xunits %7.4lf %6s add 4 sub rightJustifyText\n",
           X1,X,scale);
   myputs(PSFile,PS_pbuf);
   return(0);
}

/***************************************************************************/
int PSLText2(double X1,
             double X,
             double Y1,
             double Y,
             char  *scale,
             char  *label)
{
   /* Define the current line and position */
   sprintf(PS_pbuf,"%7.4lf xunits %7.4lf %6s add\n",X1,X,scale);
   myputs(PSFile,PS_pbuf);
   sprintf(PS_pbuf,"/Line %7.4lf yunits %7.4lf %6s add TextHeight 2 div sub 7 add \
def\n",Y1,Y,scale);
   myputs(PSFile,PS_pbuf);
   sprintf(PS_pbuf,"Line moveto\n");
   myputs(PSFile,PS_pbuf);
   /* Put the text into the file and display */
   sprintf(PS_pbuf,"(%s) show\n",label);
   myputs(PSFile,PS_pbuf);
   return(0);
}
   
/***************************************************************************/
int PSLTText2(double X1,
              double X,
              double Y1,
              double Y,
              char  *scale,
              char  *label)
{
   /* Define the current line and position */
   sprintf(PS_pbuf,"%7.4lf xunits %7.4lf %6s add\n",X1,X,scale);
   myputs(PSFile,PS_pbuf);
   sprintf(PS_pbuf,"/Line %7.4lf yunits %7.4lf %6s add TextHeight 2 div sub 7 add \
TextHeight sub def\n",Y1,Y,scale);
   myputs(PSFile,PS_pbuf);
   sprintf(PS_pbuf,"Line moveto\n");
   myputs(PSFile,PS_pbuf);
   /* Put the text into the file and display */
   sprintf(PS_pbuf,"(%s) show\n",label);
   myputs(PSFile,PS_pbuf);
   return(0);
}
   

/***************************************************************************/
/* Centers a piece of text with X,Y being the Coords of the
   TOP centre point */
int PSCTText(double X,
             double Y,
             double Offset,
             char  *label)
{
   char *buffer;
   
   buffer = label;
   while(*buffer == ' ') buffer++;
   
   /* Put the string on the stack */
   sprintf(PS_pbuf,"(%s)\n",buffer);
   myputs(PSFile,PS_pbuf);
   /* Define the current line */
   sprintf(PS_pbuf,
           "TextHeight %7.4lf yunits exch sub 2 sub /Line exch def\n",Y);
   myputs(PSFile,PS_pbuf);
   /* We are now left with label on the stack.
      Find half its width */
   sprintf(PS_pbuf,"dup stringwidth pop 2 div\n");
   myputs(PSFile,PS_pbuf);
   /* Put the X position on the stack, subtract width/2 */
   sprintf(PS_pbuf,"%7.4lf xunits exch sub\n",X);
   myputs(PSFile,PS_pbuf);
   /* We are left with the label and correct X on the stack
      Put Y on, move there and show the text */
   if (Offset == 0.0)
   {
      sprintf(PS_pbuf,"Line moveto show\n");
      myputs(PSFile,PS_pbuf);
   }
   else
   {
      sprintf(PS_pbuf,"Line TextHeight %7.4lf mul sub moveto show\n",Offset);
      myputs(PSFile,PS_pbuf);
   }
   return(0);
}

/***************************************************************************/
/* Centers a piece of text with X,Y being the Coords of the
   BOTTOM centre point */
int PSCBText(double X,
             double Y,
             double Offset,
             char  *label)
{
   char *buffer;
   
   buffer = label;
   while(*buffer == ' ') buffer++;
   
   /* Put the string on the stack */
   sprintf(PS_pbuf,"(%s)\n",buffer);
   myputs(PSFile,PS_pbuf);
   /* Define the current line */
   sprintf(PS_pbuf,
           "%7.4lf yunits 2 sub /Line exch def\n",Y);
   myputs(PSFile,PS_pbuf);
   /* We are now left with label on the stack.
      Find half its width */
   sprintf(PS_pbuf,"dup stringwidth pop 2 div\n");
   myputs(PSFile,PS_pbuf);
   /* Put the X position on the stack, subtract width/2 */
   sprintf(PS_pbuf,"%7.4lf xunits exch sub\n",X);
   myputs(PSFile,PS_pbuf);
   /* We are left with the label and correct X on the stack
      Put Y on, move there and show the text */
   if (Offset == 0.0)
   {
      sprintf(PS_pbuf,"Line moveto show\n");
      myputs(PSFile,PS_pbuf);
   }
   else
   {
      sprintf(PS_pbuf,"Line TextHeight %7.4lf mul sub moveto show\n",Offset);
      myputs(PSFile,PS_pbuf);
   }
   return(0);
}

/***************************************************************************/
char *correctcase(char *font)
{
   /* Goes through a fontname and fixes case to match the required standard */
   int i;
   /* Set the first character to UC */
   font[0] = toupper(font[0]);
   /* Set everything else to lower */
/****
   for(i=1;i<strlen(font);i++)
      font[i] = tolower(font[i]);
****/
   /* Now step through and upper the bits which need to be */
   for(i=1;i<strlen(font);i++)
   {
      /* Anything after a - */
      if(font[i]=='-')
         font[i+1] = toupper(font[i+1]);
      /* Start of the word oblique */
      if(!strncmp(font+i,"oblique",7))
         font[i] = toupper(font[i]);
      /* Start of the word italic */
      if(!strncmp(font+i,"italic",6))
         font[i] = toupper(font[i]);
      /* Start of the word roman */
      if(!strncmp(font+i,"roman",5))
         font[i] = toupper(font[i]);
      /* Start of the word bold */
      if(!strncmp(font+i,"bold",4))
         font[i] = toupper(font[i]);
   }
   return(font);
}

/***************************************************************************/
int PSFont(char *fontname,
           int  size)
{
   char *font;
   
   font = (char *)malloc(81 * sizeof(char));
   
   StringToUpper(fontname,font);

   if(!strncmp(font,"TIMES",5))
   {
      if(font[5] != '-')
         strcpy(fontname+5,"-Roman\0");
   }
   
   sprintf(PS_pbuf,"/%s findfont %d scalefont setfont\n",correctcase(fontname),size);
   myputs(PSFile,PS_pbuf);
   sprintf(PS_pbuf,"/TextHeight %d def\n",size);
   myputs(PSFile,PS_pbuf);
   return(0);
}



/***************************************************************************/
int PSSetDash(char *linepatt)
{
   sprintf(PS_pbuf,"[%s] 0 setdash\n",linepatt);
   myputs(PSFile,PS_pbuf);
   return(0);
}

/***************************************************************************/
int PSClearDash(void)
{
   sprintf(PS_pbuf,"[] 0 setdash\n");
   myputs(PSFile,PS_pbuf);
   return(0);
}

/***************************************************************************/
int PSThick(double thickness)
{
   sprintf(PS_pbuf,"%lf setlinewidth\n",thickness);
   myputs(PSFile,PS_pbuf);
   return(0);
}
