/***************************************************************************

   Program:    AMPlot2
   File:       svg.h

   Version:    V1.0
   Date:       11.12.26
   Function:   Include file for the SVG (Scalable Vector Graphics) routines

   Copyright:  SciTech Software 1992
   Author:     Dr. Andrew C. R. Martin

****************************************************************************

   Revision History:
   =================
   11.12.26 Original

***************************************************************************/
#ifndef _SVG_H
#define _SVG_H

#include <exec/types.h>
#include <dos/dosextens.h>

/* Prototypes for functions defined in svg.c */
int SVGInit(struct FileHandle *fh,
            char   *FName,
            char   *creator,
            double xpicsize,
            double ypicsize,
            double hatchspace,
            double hatchthick,
            char   *AltFont);
int SVGEnd(void);
int SVGMove(double X,
            double Y);
int SVGDraw(double X,
            double Y);
int SVGDrawRel(double X,
               double Y);
int SVGStroke(void);
int SVGThick(double thickness);
int SVGColour(unsigned long rgb);
int SVGSetDash(char *linepatt);
int SVGClearDash(void);
int SVGLineCap(int cap);
int SVGFont(char   *fontname,
            double size);
int SVGMark(double X,
            double Y,
            int    mark,
            double dpsize);
int SVGLText(double X,
             double Y,
             char   *label);
int SVGLCText(double X,
              double Y,
              char   *label);
int SVGROffText(double X,
                double Y,
                double offset,
                char   *label);
int SVGCTText(double X,
              double Y,
              double Offset,
              char   *label);
int SVGCBText(double X,
              double Y,
              double Offset,
              char   *label);
int SVGVText(double x,
             double y,
             double xoff,
             char   *text,
             char   *font,
             double size,
             char   *label,
             char   *lfont,
             double lsize);
int SVGFillRect(double x1,
                double y1,
                double x2,
                double y2,
                int    pattern,
                int    hatching);
int SVGWedge(double xc,
             double yc,
             double rad,
             double start,
             double end,
             int    pattern,
             int    hatching);

#endif
