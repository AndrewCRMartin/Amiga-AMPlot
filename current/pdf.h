/***************************************************************************

   Program:    AMPlot2
   File:       pdf.h

   Version:    V1.0
   Date:       11.12.26
   Function:   Include file for the PDF (Portable Document Format) routines

   Copyright:  SciTech Software 1992
   Author:     Dr. Andrew C. R. Martin

****************************************************************************

   Revision History:
   =================
   11.12.26 Original

***************************************************************************/
#ifndef _PDF_H
#define _PDF_H

#include <exec/types.h>
#include <dos/dosextens.h>

/* Prototypes for functions defined in pdf.c */
int PDFInit(struct FileHandle *fh,
            char   *FName,
            char   *creator,
            double xpicsize,
            double ypicsize,
            double hatchspace,
            double hatchthick,
            char   *AltFont);
int PDFEnd(void);
int PDFMove(double X,
            double Y);
int PDFDraw(double X,
            double Y);
int PDFDrawRel(double X,
               double Y);
int PDFStroke(void);
int PDFThick(double thickness);
int PDFColour(unsigned long rgb);
int PDFSetDash(char *linepatt);
int PDFClearDash(void);
int PDFLineCap(int cap);
int PDFFont(char   *fontname,
            double size);
int PDFMark(double X,
            double Y,
            int    mark,
            double dpsize);
int PDFLText(double X,
             double Y,
             char   *label);
int PDFLCText(double X,
              double Y,
              char   *label);
int PDFROffText(double X,
                double Y,
                double offset,
                char   *label);
int PDFCTText(double X,
              double Y,
              double Offset,
              char   *label);
int PDFCBText(double X,
              double Y,
              double Offset,
              char   *label);
int PDFVText(double x,
             double y,
             double xoff,
             char   *text,
             char   *font,
             double size,
             char   *label,
             char   *lfont,
             double lsize);
int PDFFillRect(double x1,
                double y1,
                double x2,
                double y2,
                int    pattern,
                int    hatching);
int PDFWedge(double xc,
             double yc,
             double rad,
             double start,
             double end,
             int    pattern,
             int    hatching);

#endif
