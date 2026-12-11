/****************************************************************************

   Program:    AMPlot2
   File:       pdf.c

   Version:    V1.0
   Date:       11.12.26
   Function:   PDF (Portable Document Format) plotting routines

   Copyright:  SciTech Software 1992
   Author:     Dr. Andrew C. R. Martin

*****************************************************************************

   This program is copyright. Any copying without the permission of
   SciTech Software is illegal.

*****************************************************************************

   Description:
   ============
   Writes a plot as a one page PDF file. The routines mirror the
   PostScript ones (psroutines.c), as the SVG ones (svg.c) do: positions
   are given from 0.0 to 1.0 across the plot, which is xpicsize by
   ypicsize inches; offsets, sizes and thicknesses are in points. The
   page's units are points, with y up the page, as PostScript's.

   Text is in the 14 standard PDF fonts, which every PDF reader has, so
   none is included in the file: a PostScript font name is given the
   standard font nearest it (Palatino, New Century Schoolbook and Bookman
   are given Times; Avant Garde and Helvetica Narrow, Helvetica; Zapf
   Chancery, Times Italic). Their widths, below, place text by its width
   as PostScript's stringwidth does. Characters are Latin-1 (the text
   fonts are given WinAnsiEncoding, which agrees with it).

   The page is the area everything was drawn in, worked out as the plot
   is written: the drawing is written first, as the page's contents,
   then the page and the other objects, with its size.

   Lines are collected as one path until PDFStroke(). The pen's colour,
   thickness, dashes and line ends are set as the path is started:
   changing them part way through a line strokes the line so far first.
   Text: the control codes of PSShowText() are handled: \c a character
   in the alternate font, ^c or ^{text} raised, _c or _{text} lowered.

*****************************************************************************

   Usage:
   ======
   PDFInit(fh, ...) with an open AmigaDOS file at its start, then the
   drawing routines, then PDFEnd() before closing the file.

*****************************************************************************

   Revision History:
   =================
   11.12.26 Original

****************************************************************************/
/* Includes
*/
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <math.h>
#include <exec/types.h>
#include <dos/dos.h>
#include <proto/dos.h>
#include "pdf.h"

/***************************************************************************/
/* Defines
*/
#define PDF_PAD      4.0      /* Margin round the drawing (pt)             */
#define PDF_MAXTEXT  160
#define PDF_NFONTS   14       /* The standard fonts                        */
#define PDF_SYMBOL   12
#define PDF_DINGBATS 13

#ifndef PI
#define PI 3.14159265358979323846
#endif

/***************************************************************************/
/* Statics
*/
static struct FileHandle *PDFFile = NULL;
static char    PDF_pbuf[512];
static long    PDFPos        = 0,        /* Bytes written                  */
               PDFStreamPos  = 0,        /* Where the contents start       */
               PDFObjPos[8];             /* Where objects 1-7 start        */
static double  PDFxpic       = 5.0,      /* Plot size (inches)             */
               PDFypic       = 5.0,
               PDFHatchSpace = 2.0,      /* Hatching (pt)                  */
               PDFHatchThick = 0.5,
               PDFThickness  = 1.0,      /* Line thickness (pt)            */
               PDFLastX      = 0.0,      /* Current point (pt)             */
               PDFLastY      = 0.0,
               PDFTextHeight = 10.0,
               PDFXMin, PDFXMax,         /* Area drawn in (pt)             */
               PDFYMin, PDFYMax;
static unsigned long PDFRGB  = 0;        /* Pen colour 0xRRGGBB            */
static int     PDFPathOpen   = 0,        /* A path is being written        */
               PDFPathPoints = 0,        /* Points on this line of it      */
               PDFCap        = 0,        /* 0: butt, 1: round, 2: square   */
               PDFGotLimits  = 0,
               PDFFontNum    = 0,        /* Current font (standard font)   */
               PDFAltFont    = PDF_SYMBOL,
               PDFUsed[PDF_NFONTS];      /* Standard fonts used            */
static char    PDFDash[40]   = "",       /* Dash pattern, "" for none      */
               PDFTitle[160] = "",
               PDFCreator[80] = "";

/* What has been set in the page's graphics state, so that it is only
   set again when it changes                                               */
typedef struct
{
   double        thick;
   unsigned long stroke,
                 fill;
   int           cap;
   char          dash[40];
}  PDFSTATE;
static PDFSTATE PDFGS;

/* The standard fonts: their names, and the width table of each (-1:
   Courier's 600 throughout; -2: ZapfDingbats, an estimate)              */
static char *PDFFontNames[PDF_NFONTS] =
{  "Times-Roman",     "Times-Bold",     "Times-Italic",
   "Times-BoldItalic","Helvetica",      "Helvetica-Bold",
   "Helvetica-Oblique","Helvetica-BoldOblique",
   "Courier",         "Courier-Bold",   "Courier-Oblique",
   "Courier-BoldOblique", "Symbol",     "ZapfDingbats"
};
static int PDFWidthTable[PDF_NFONTS] =
{  0, 1, 2, 3, 4, 5, 4, 5, -1, -1, -1, -1, 6, -2 };

/* Character widths (1/1000 of the font size), codes 32-255: Latin-1
   (WinAnsiEncoding) for the text fonts, the font's own encoding for
   Symbol. From the metrics of the URW fonts made to match them.        */
static unsigned short PDFWidths[7][224] =
{
   /* Times-Roman */
   {
       250,  333,  408,  500,  500,  833,  778,  180,  333,  333,  500,  564,  250,  333,
       250,  278,  500,  500,  500,  500,  500,  500,  500,  500,  500,  500,  278,  278,
       564,  564,  564,  444,  921,  722,  667,  667,  722,  611,  556,  722,  722,  333,
       389,  722,  611,  889,  722,  722,  556,  722,  667,  556,  611,  722,  722,  944,
       722,  722,  611,  333,  278,  333,  469,  500,  333,  444,  500,  444,  500,  444,
       333,  500,  500,  278,  278,  500,  278,  778,  500,  500,  500,  500,  333,  389,
       278,  500,  500,  722,  500,  500,  444,  480,  200,  480,  541,    0,    0,    0,
         0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
         0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
         0,    0,  250,  333,  500,  500,  500,  500,  200,  500,  333,  760,  276,  500,
       564,  333,  760,  333,  400,  564,  300,  300,  333,  500,  453,  250,  333,  300,
       310,  500,  750,  750,  750,  444,  722,  722,  722,  722,  722,  722,  889,  667,
       611,  611,  611,  611,  333,  333,  333,  333,  722,  722,  722,  722,  722,  722,
       722,  564,  722,  722,  722,  722,  722,  722,  556,  500,  444,  444,  444,  444,
       444,  444,  667,  444,  444,  444,  444,  444,  278,  278,  278,  278,  500,  500,
       500,  500,  500,  500,  500,  564,  500,  500,  500,  500,  500,  500,  500,  500
   },
   /* Times-Bold */
   {
       250,  333,  555,  500,  500, 1000,  833,  278,  333,  333,  500,  570,  250,  333,
       250,  278,  500,  500,  500,  500,  500,  500,  500,  500,  500,  500,  333,  333,
       570,  570,  570,  500,  930,  722,  667,  722,  722,  667,  611,  778,  778,  389,
       500,  778,  667,  944,  722,  778,  611,  778,  722,  556,  667,  722,  722, 1000,
       722,  722,  667,  333,  278,  333,  581,  500,  333,  500,  556,  444,  556,  444,
       333,  500,  556,  278,  333,  556,  278,  833,  556,  500,  556,  556,  444,  389,
       333,  556,  500,  722,  500,  500,  444,  394,  220,  394,  520,    0,    0,    0,
         0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
         0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
         0,    0,  250,  333,  500,  500,  500,  500,  220,  500,  333,  747,  300,  500,
       570,  333,  747,  333,  400,  570,  300,  300,  333,  556,  540,  250,  333,  300,
       330,  500,  750,  750,  750,  500,  722,  722,  722,  722,  722,  722, 1000,  722,
       667,  667,  667,  667,  389,  389,  389,  389,  722,  722,  778,  778,  778,  778,
       778,  570,  778,  722,  722,  722,  722,  722,  611,  556,  500,  500,  500,  500,
       500,  500,  722,  444,  444,  444,  444,  444,  278,  278,  278,  278,  500,  556,
       500,  500,  500,  500,  500,  570,  500,  556,  556,  556,  556,  500,  556,  500
   },
   /* Times-Italic */
   {
       250,  333,  420,  500,  500,  833,  778,  214,  333,  333,  500,  675,  250,  333,
       250,  278,  500,  500,  500,  500,  500,  500,  500,  500,  500,  500,  333,  333,
       675,  675,  675,  500,  920,  611,  611,  667,  722,  611,  611,  722,  722,  333,
       444,  667,  556,  833,  667,  722,  611,  722,  611,  500,  556,  722,  611,  833,
       611,  556,  556,  389,  278,  389,  422,  500,  333,  500,  500,  444,  500,  444,
       278,  500,  500,  278,  278,  444,  278,  722,  500,  500,  500,  500,  389,  389,
       278,  500,  444,  667,  444,  444,  389,  400,  275,  400,  541,    0,    0,    0,
         0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
         0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
         0,    0,  250,  389,  500,  500,  500,  500,  275,  500,  333,  760,  276,  500,
       675,  333,  760,  333,  400,  675,  300,  300,  333,  500,  523,  250,  333,  300,
       310,  500,  750,  750,  750,  500,  611,  611,  611,  611,  611,  611,  889,  667,
       611,  611,  611,  611,  333,  333,  333,  333,  722,  667,  722,  722,  722,  722,
       722,  675,  722,  722,  722,  722,  722,  556,  611,  500,  500,  500,  500,  500,
       500,  500,  667,  444,  444,  444,  444,  444,  278,  278,  278,  278,  500,  500,
       500,  500,  500,  500,  500,  675,  500,  500,  500,  500,  500,  444,  500,  444
   },
   /* Times-BoldItalic */
   {
       250,  389,  555,  500,  500,  833,  778,  278,  333,  333,  500,  570,  250,  333,
       250,  278,  500,  500,  500,  500,  500,  500,  500,  500,  500,  500,  333,  333,
       570,  570,  570,  500,  832,  667,  667,  667,  722,  667,  667,  722,  778,  389,
       500,  667,  611,  889,  722,  722,  611,  722,  667,  556,  611,  722,  667,  889,
       667,  611,  611,  333,  278,  333,  570,  500,  333,  500,  500,  444,  500,  444,
       333,  500,  556,  278,  278,  500,  278,  778,  556,  500,  500,  500,  389,  389,
       278,  556,  444,  667,  500,  444,  389,  348,  220,  348,  570,    0,    0,    0,
         0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
         0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
         0,    0,  250,  389,  500,  500,  500,  500,  220,  500,  333,  747,  266,  500,
       606,  333,  747,  333,  400,  570,  300,  300,  333,  576,  500,  250,  333,  300,
       300,  500,  750,  750,  750,  500,  667,  667,  667,  667,  667,  667,  944,  667,
       667,  667,  667,  667,  389,  389,  389,  389,  722,  722,  722,  722,  722,  722,
       722,  570,  722,  722,  722,  722,  722,  611,  611,  500,  500,  500,  500,  500,
       500,  500,  722,  444,  444,  444,  444,  444,  278,  278,  278,  278,  500,  556,
       500,  500,  500,  500,  500,  570,  500,  556,  556,  556,  556,  444,  500,  444
   },
   /* Helvetica */
   {
       278,  278,  355,  556,  556,  889,  667,  191,  333,  333,  389,  584,  278,  333,
       278,  278,  556,  556,  556,  556,  556,  556,  556,  556,  556,  556,  278,  278,
       584,  584,  584,  556, 1015,  667,  667,  722,  722,  667,  611,  778,  722,  278,
       500,  667,  556,  833,  722,  778,  667,  778,  722,  667,  611,  722,  667,  944,
       667,  667,  611,  278,  278,  278,  469,  556,  333,  556,  556,  500,  556,  556,
       278,  556,  556,  222,  222,  500,  222,  833,  556,  556,  556,  556,  333,  500,
       278,  556,  500,  722,  500,  500,  500,  334,  260,  334,  584,    0,    0,    0,
         0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
         0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
         0,    0,  278,  333,  556,  556,  556,  556,  260,  556,  333,  737,  370,  556,
       584,  333,  737,  333,  400,  584,  333,  333,  333,  556,  537,  278,  333,  333,
       365,  556,  834,  834,  834,  611,  667,  667,  667,  667,  667,  667, 1000,  722,
       667,  667,  667,  667,  278,  278,  278,  278,  722,  722,  778,  778,  778,  778,
       778,  584,  778,  722,  722,  722,  722,  667,  667,  611,  556,  556,  556,  556,
       556,  556,  889,  500,  556,  556,  556,  556,  278,  278,  278,  278,  556,  556,
       556,  556,  556,  556,  556,  584,  611,  556,  556,  556,  556,  500,  556,  500
   },
   /* Helvetica-Bold */
   {
       278,  333,  474,  556,  556,  889,  722,  238,  333,  333,  389,  584,  278,  333,
       278,  278,  556,  556,  556,  556,  556,  556,  556,  556,  556,  556,  333,  333,
       584,  584,  584,  611,  975,  722,  722,  722,  722,  667,  611,  778,  722,  278,
       556,  722,  611,  833,  722,  778,  667,  778,  722,  667,  611,  722,  667,  944,
       667,  667,  611,  333,  278,  333,  584,  556,  333,  556,  611,  556,  611,  556,
       333,  611,  611,  278,  278,  556,  278,  889,  611,  611,  611,  611,  389,  556,
       333,  611,  556,  778,  556,  556,  500,  389,  280,  389,  584,    0,    0,    0,
         0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
         0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
         0,    0,  278,  333,  556,  556,  556,  556,  280,  556,  333,  737,  370,  556,
       584,  333,  737,  333,  400,  584,  333,  333,  333,  611,  556,  278,  333,  333,
       365,  556,  834,  834,  834,  611,  722,  722,  722,  722,  722,  722, 1000,  722,
       667,  667,  667,  667,  278,  278,  278,  278,  722,  722,  778,  778,  778,  778,
       778,  584,  778,  722,  722,  722,  722,  667,  667,  611,  556,  556,  556,  556,
       556,  556,  889,  556,  556,  556,  556,  556,  278,  278,  278,  278,  611,  611,
       611,  611,  611,  611,  611,  584,  611,  611,  611,  611,  611,  556,  611,  556
   },
   /* Symbol */
   {
       250,  333,  713,  500,  549,  833,  778,  439,  333,  333,  500,  549,  250,  549,
       250,  278,  500,  500,  500,  500,  500,  500,  500,  500,  500,  500,  278,  278,
       549,  549,  549,  444,  549,  722,  667,  722,  612,  611,  763,  603,  722,  333,
       631,  722,  686,  889,  722,  722,  768,  741,  556,  592,  611,  690,  439,  768,
       645,  795,  611,  333,  863,  333,  658,  500,  500,  631,  549,  549,  494,  439,
       521,  411,  603,  329,  603,  549,  549,  576,  521,  549,  549,  521,  549,  603,
       439,  576,  713,  686,  493,  686,  494,  480,  200,  480,  549,    0,  790,    0,
         0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
         0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
         0,    0,  750,  620,  247,  549,  167,  713,  500,  753,  753,  753,  753, 1042,
       987,  603,  987,  603,  400,  549,  411,  549,  549,  713,  494,  460,  549,  549,
       549,  549, 1000,  603, 1000,  658,  823,  686,  795,  987,  768,  768,  823,  768,
       768,  713,  713,  713,  713,  713,  713,  713,  768,  713,  790,  790,  890,  823,
       549,  250,  713,  603,  603, 1042,  987,  603,  987,  603,  494,  329,  790,  790,
       786,  713,  384,  384,  384,  384,  384,  384,  494,  494,  494,  494,    0,  329,
       274,  686,  686,  686,  384,  384,  384,  384,  384,  384,  494,  494,  494,    0
   }
};

/***************************************************************************/
/* Prototypes of static functions
*/
static void   Put(char *s);
static double PDFX(double X);
static double PDFY(double Y);
static void   Limits(double x, double y);
static int    FontNumber(char *psname);
static double CharWidth(int font, int c);
static double TextWidth(char *text, double size);
static void   PutString(char *text);
static void   PutText(char *text);
static void   WriteText(double x, double y, int anchor, int vertical,
                        char *label);
static void   StrokeState(void);
static void   FillState(unsigned long rgb);
static void   SaveState(PDFSTATE *s);
static void   RestoreState(PDFSTATE *s);
static void   ArcPath(double xc, double yc, double rad, double start,
                      double end, int moveto);
static void   WedgePath(double xc, double yc, double rad, double start,
                        double end);
static void   Hatch(double x1, double y1, double x2, double y2,
                    int pattern);
static double GreyOf(int pattern);

/***************************************************************************/
/* Writes a string, counting the bytes for the cross-reference table       */
static void Put(char *s)
{
   long len = (long)strlen(s);

   if(len)
   {
      Write((BPTR)PDFFile, (APTR)s, len);
      PDFPos += len;
   }
}

/***************************************************************************/
/*>int PDFInit(struct FileHandle *fh, char *FName, char *creator,
               double xpicsize, double ypicsize, double hatchspace,
               double hatchthick, char *AltFont)
   ---------------------------------------------------------------------
   Starts the PDF file: its header, then the page's contents, which the
   drawing routines write.
   11.12.26 Original
*/
int PDFInit(struct FileHandle *fh,
            char   *FName,
            char   *creator,
            double xpicsize,
            double ypicsize,
            double hatchspace,
            double hatchthick,
            char   *AltFont)
{
   int i;

   PDFFile       = fh;
   PDFPos        = 0;
   PDFxpic       = xpicsize;
   PDFypic       = ypicsize;
   PDFHatchSpace = (hatchspace > 0.1 ? hatchspace : 0.1);
   PDFHatchThick = hatchthick;
   PDFThickness  = 1.0;
   PDFRGB        = 0;
   PDFPathOpen   = 0;
   PDFCap        = 0;
   PDFGotLimits  = 0;
   PDFDash[0]    = '\0';
   PDFTextHeight = 10.0;
   PDFFontNum    = 0;
   PDFAltFont    = FontNumber(AltFont);
   for(i=0; i<PDF_NFONTS; i++) PDFUsed[i] = 0;
   for(i=0; i<8; i++)          PDFObjPos[i] = 0;

   strncpy(PDFTitle, FName, 159);
   PDFTitle[159] = '\0';
   strncpy(PDFCreator, creator, 79);
   PDFCreator[79] = '\0';

   /* PDF's own starting state                                            */
   PDFGS.thick   = 1.0;
   PDFGS.stroke  = 0;
   PDFGS.fill    = 0;
   PDFGS.cap     = 0;
   PDFGS.dash[0] = '\0';

   /* The header; the second line marks the file as binary                */
   Put("%PDF-1.4\n%\342\343\317\323\n");

   /* Object 4, the page's contents: its length is object 5             */
   PDFObjPos[4] = PDFPos;
   Put("4 0 obj\n<< /Length 5 0 R >>\nstream\n");
   PDFStreamPos = PDFPos;

   return(0);
}

/***************************************************************************/
/*>int PDFEnd(void)
   ----------------
   Ends the page's contents and writes the rest of the file: the fonts,
   the page (sized to what was drawn), the document's catalogue and
   information, and the cross-reference table.
   11.12.26 Original
*/
int PDFEnd(void)
{
   long   length,
          xref,
          fontobj[PDF_NFONTS];
   int    i,
          nobj;
   double x0, y0, x1, y1;

   PDFStroke();
   length = PDFPos - PDFStreamPos;
   Put("\nendstream\nendobj\n");

   PDFObjPos[5] = PDFPos;
   sprintf(PDF_pbuf,"5 0 obj\n%ld\nendobj\n",length);
   Put(PDF_pbuf);

   /* The information dictionary                                          */
   PDFObjPos[6] = PDFPos;
   Put("6 0 obj\n<< /Title ");
   PutString(PDFTitle);
   Put(" /Producer ");
   PutString(PDFCreator);
   Put(" >>\nendobj\n");

   /* The fonts, from object 7                                            */
   nobj = 7;
   for(i=0; i<PDF_NFONTS; i++)
   {
      fontobj[i] = 0;
      if(PDFUsed[i])
      {
         fontobj[i] = PDFPos;
         sprintf(PDF_pbuf,"%d 0 obj\n<< /Type /Font /Subtype /Type1 \
/BaseFont /%s",nobj,PDFFontNames[i]);
         Put(PDF_pbuf);
         if(i != PDF_SYMBOL && i != PDF_DINGBATS)
            Put(" /Encoding /WinAnsiEncoding");
         Put(" >>\nendobj\n");
         nobj++;
      }
   }

   /* The page                                                            */
   if(!PDFGotLimits)
   {
      PDFXMin = PDFYMin = 0.0;
      PDFXMax = PDFYMax = 72.0;
   }
   x0 = PDFXMin - PDF_PAD;
   y0 = PDFYMin - PDF_PAD;
   x1 = PDFXMax + PDF_PAD;
   y1 = PDFYMax + PDF_PAD;

   PDFObjPos[3] = PDFPos;
   sprintf(PDF_pbuf,"3 0 obj\n<< /Type /Page /Parent 2 0 R \
/MediaBox [%.2f %.2f %.2f %.2f]\n/Contents 4 0 R /Resources << \
/ProcSet [/PDF /Text] /Font <<",x0,y0,x1,y1);
   Put(PDF_pbuf);
   nobj = 7;
   for(i=0; i<PDF_NFONTS; i++)
   {
      if(PDFUsed[i])
      {
         sprintf(PDF_pbuf," /F%d %d 0 R",i,nobj++);
         Put(PDF_pbuf);
      }
   }
   Put(" >> >> >>\nendobj\n");

   PDFObjPos[2] = PDFPos;
   Put("2 0 obj\n<< /Type /Pages /Kids [3 0 R] /Count 1 >>\nendobj\n");

   PDFObjPos[1] = PDFPos;
   Put("1 0 obj\n<< /Type /Catalog /Pages 2 0 R >>\nendobj\n");

   /* The cross-reference table: each entry 20 bytes                      */
   xref = PDFPos;
   sprintf(PDF_pbuf,"xref\n0 %d\n0000000000 65535 f \n",nobj);
   Put(PDF_pbuf);
   for(i=1; i<=6; i++)
   {
      sprintf(PDF_pbuf,"%010ld 00000 n \n",PDFObjPos[i]);
      Put(PDF_pbuf);
   }
   for(i=0; i<PDF_NFONTS; i++)
   {
      if(PDFUsed[i])
      {
         sprintf(PDF_pbuf,"%010ld 00000 n \n",fontobj[i]);
         Put(PDF_pbuf);
      }
   }
   sprintf(PDF_pbuf,"trailer\n<< /Size %d /Root 1 0 R /Info 6 0 R >>\n\
startxref\n%ld\n%%%%EOF\n",nobj,xref);
   Put(PDF_pbuf);

   return(0);
}

/***************************************************************************/
/* Positions: 0.0 to 1.0 across the plot to points                         */
static double PDFX(double X)
{
   return(X * PDFxpic * 72.0);
}

static double PDFY(double Y)
{
   return(Y * PDFypic * 72.0);
}

/* Extend the area drawn in to take in x,y (pt)                            */
static void Limits(double x, double y)
{
   if(!PDFGotLimits)
   {
      PDFXMin = PDFXMax = x;
      PDFYMin = PDFYMax = y;
      PDFGotLimits = 1;
      return;
   }
   if(x < PDFXMin) PDFXMin = x;
   if(x > PDFXMax) PDFXMax = x;
   if(y < PDFYMin) PDFYMin = y;
   if(y > PDFYMax) PDFYMax = y;
}

/***************************************************************************/
/* The graphics state: set what has changed                                */
static void StrokeState(void)
{
   if(PDFThickness != PDFGS.thick)
   {
      sprintf(PDF_pbuf,"%.3f w\n",PDFThickness);
      Put(PDF_pbuf);
      PDFGS.thick = PDFThickness;
   }
   if(PDFRGB != PDFGS.stroke)
   {
      sprintf(PDF_pbuf,"%.3f %.3f %.3f RG\n",
              ((PDFRGB >> 16) & 0xFF) / 255.0,
              ((PDFRGB >>  8) & 0xFF) / 255.0,
              ( PDFRGB        & 0xFF) / 255.0);
      Put(PDF_pbuf);
      PDFGS.stroke = PDFRGB;
   }
   if(strcmp(PDFDash, PDFGS.dash))
   {
      sprintf(PDF_pbuf,"[%s] 0 d\n",PDFDash);
      Put(PDF_pbuf);
      strcpy(PDFGS.dash, PDFDash);
   }
   if(PDFCap != PDFGS.cap)
   {
      sprintf(PDF_pbuf,"%d J\n",PDFCap);
      Put(PDF_pbuf);
      PDFGS.cap = PDFCap;
   }
}

static void FillState(unsigned long rgb)
{
   if(rgb != PDFGS.fill)
   {
      sprintf(PDF_pbuf,"%.3f %.3f %.3f rg\n",
              ((rgb >> 16) & 0xFF) / 255.0,
              ((rgb >>  8) & 0xFF) / 255.0,
              ( rgb        & 0xFF) / 255.0);
      Put(PDF_pbuf);
      PDFGS.fill = rgb;
   }
}

/* q and Q: what was set inside is forgotten after                         */
static void SaveState(PDFSTATE *s)
{
   *s = PDFGS;
   Put("q\n");
}

static void RestoreState(PDFSTATE *s)
{
   Put("Q\n");
   PDFGS = *s;
}

/***************************************************************************/
/*>int PDFMove(double X, double Y)
   -------------------------------
   Move to X,Y: a new part of the current path.
   11.12.26 Original
*/
int PDFMove(double X,
            double Y)
{
   PDFLastX = PDFX(X);
   PDFLastY = PDFY(Y);
   if(!PDFPathOpen)
   {
      StrokeState();
      PDFPathOpen   = 1;
      PDFPathPoints = 0;
   }
   sprintf(PDF_pbuf,"%.3f %.3f m\n",PDFLastX,PDFLastY);
   Put(PDF_pbuf);
   Limits(PDFLastX,PDFLastY);
   return(0);
}

/* A line to x,y (pt) on the path, opened at the current point if need be */
static void LineTo(double x, double y)
{
   if(!PDFPathOpen)
   {
      StrokeState();
      sprintf(PDF_pbuf,"%.3f %.3f m\n",PDFLastX,PDFLastY);
      Put(PDF_pbuf);
      PDFPathOpen   = 1;
      PDFPathPoints = 0;
   }
   sprintf(PDF_pbuf,"%.3f %.3f l\n",x,y);
   Put(PDF_pbuf);
   PDFLastX = x;
   PDFLastY = y;
   Limits(x,y);
}

/***************************************************************************/
/*>int PDFDraw(double X, double Y)
   -------------------------------
   Draw to X,Y
   11.12.26 Original
*/
int PDFDraw(double X,
            double Y)
{
   LineTo(PDFX(X), PDFY(Y));
   return(0);
}

/***************************************************************************/
/*>int PDFDrawRel(double X, double Y)
   ----------------------------------
   Draw X,Y (points) from the current point
   11.12.26 Original
*/
int PDFDrawRel(double X,
               double Y)
{
   LineTo(PDFLastX + X, PDFLastY + Y);
   return(0);
}

/***************************************************************************/
/*>int PDFStroke(void)
   -------------------
   Draws the current path in the pen's line, and starts a new one.
   11.12.26 Original
*/
int PDFStroke(void)
{
   if(PDFPathOpen)
   {
      Put("S\n");
      PDFPathOpen = 0;
   }
   return(0);
}

/***************************************************************************/
/*>int PDFThick(double thickness)
   ------------------------------
   Set the line thickness (pt)
   11.12.26 Original
*/
int PDFThick(double thickness)
{
   if(thickness != PDFThickness) PDFStroke();
   PDFThickness = thickness;
   return(0);
}

/***************************************************************************/
/*>int PDFColour(unsigned long rgb)
   --------------------------------
   Set the pen colour (0xRRGGBB): lines, marks, text and hatching are
   drawn in it. Black to start with.
   11.12.26 Original
*/
int PDFColour(unsigned long rgb)
{
   rgb &= 0xFFFFFFUL;
   if(rgb != PDFRGB) PDFStroke();
   PDFRGB = rgb;
   return(0);
}

/***************************************************************************/
/*>int PDFSetDash(char *linepatt)
   ------------------------------
   Set a dash pattern: lengths in points, as for PSSetDash()
   11.12.26 Original
*/
int PDFSetDash(char *linepatt)
{
   if(strncmp(linepatt, PDFDash, 39)) PDFStroke();
   strncpy(PDFDash, linepatt, 39);
   PDFDash[39] = '\0';
   return(0);
}

/***************************************************************************/
/*>int PDFClearDash(void)
   ----------------------
   Solid lines
   11.12.26 Original
*/
int PDFClearDash(void)
{
   if(PDFDash[0]) PDFStroke();
   PDFDash[0] = '\0';
   return(0);
}

/***************************************************************************/
/*>int PDFLineCap(int cap)
   -----------------------
   Line ends, as PostScript's setlinecap: 0 butt, 1 round, 2 square
   11.12.26 Original
*/
int PDFLineCap(int cap)
{
   if(cap != PDFCap) PDFStroke();
   PDFCap = cap;
   return(0);
}

/***************************************************************************/
/* The standard font for a PostScript font name                            */
static int FontNumber(char *psname)
{
   char lower[80];
   int  i,
        bold,
        italic;

   for(i=0; psname[i] && i<79; i++) lower[i] = tolower(psname[i]);
   lower[i] = '\0';

   if(!strncmp(lower, "symbol", 6))       return(PDF_SYMBOL);
   if(!strncmp(lower, "zapfdingbats", 12)) return(PDF_DINGBATS);
   if(!strncmp(lower, "zapfchancery", 12)) return(2);   /* Times-Italic   */

   bold   = (strstr(lower, "bold")  || strstr(lower, "demi") ||
             strstr(lower, "black") || strstr(lower, "heavy")) ? 1 : 0;
   italic = (strstr(lower, "italic") || strstr(lower, "oblique")) ? 1 : 0;

   if(!strncmp(lower, "helvetica", 9) || !strncmp(lower, "avantgarde", 10))
      return(4 + bold + 2*italic);
   if(!strncmp(lower, "courier", 7))
      return(8 + bold + 2*italic);
   return(bold + 2*italic);         /* Times, and anything else           */
}

/***************************************************************************/
/*>int PDFFont(char *fontname, double size)
   ----------------------------------------
   Set the font (a PostScript name) and size (pt)
   11.12.26 Original
*/
int PDFFont(char   *fontname,
            double size)
{
   PDFFontNum    = FontNumber(fontname);
   PDFTextHeight = size;
   return(0);
}

/* A character's width in a standard font, as a fraction of the size     */
static double CharWidth(int font, int c)
{
   int table = PDFWidthTable[font];

   if(table == -1) return(0.6);
   if(table == -2) return(0.8);
   if(c < 32 || c > 255) return(0.0);
   return(PDFWidths[table][c-32] / 1000.0);
}

/***************************************************************************/
/* The runs of text in a label, as PSShowText() shows them: for each, the
   font, size, rise and characters. Calls back with each run.              */
typedef struct
{
   int    font;
   double size,
          rise;
   char   text[PDF_MAXTEXT+1];
}  PDFRUN;

static int NextRun(char *text, int *pos, PDFRUN *run)
{
   int i = *pos,
       n = strlen(text),
       j = 0,
       kind;

   if(i >= n) return(0);

   run->font = PDFFontNum;
   run->size = PDFTextHeight;
   run->rise = 0.0;

   if(text[i] == '\\' && i+1 < n)                  /* Alternate font       */
   {
      run->font    = PDFAltFont;
      run->text[0] = text[i+1];
      run->text[1] = '\0';
      *pos = i + 2;
      return(1);
   }

   if((text[i] == '^' || text[i] == '_') && i+1 < n)
   {
      /* As PostScript's raise and lower: two thirds the size, up half
         the text height or down a quarter of it                          */
      kind = text[i];
      if(text[++i] == '{')
      {
         while(++i < n && text[i] != '}' && j < PDF_MAXTEXT)
            run->text[j++] = text[i];
         i++;
      }
      else
         run->text[j++] = text[i++];
      run->text[j] = '\0';
      run->size = PDFTextHeight / 1.5;
      run->rise = (kind == '^') ? PDFTextHeight / 2.0 : -PDFTextHeight / 4.0;
      *pos = i;
      return(1);
   }

   /* Ordinary text, up to the next control code                          */
   while(i < n && j < PDF_MAXTEXT &&
         !((text[i] == '\\' || text[i] == '^' || text[i] == '_') && i+1 < n))
      run->text[j++] = text[i++];
   run->text[j] = '\0';
   *pos = i;
   return(1);
}

/* The width of a label, its control codes as shown, at size (pt)          */
static double TextWidth(char *text, double size)
{
   PDFRUN run;
   double width = 0.0,
          saveheight = PDFTextHeight;
   int    pos = 0;
   char   *p;

   PDFTextHeight = size;
   while(NextRun(text, &pos, &run))
   {
      for(p=run.text; *p; p++)
         width += CharWidth(run.font, (unsigned char)*p) * run.size;
   }
   PDFTextHeight = saveheight;
   return(width);
}

/* A PDF string: ( ) and \ escaped, others than printable ASCII in octal  */
static void PutString(char *text)
{
   char buf[90];
   int  j = 0;
   unsigned char c;

   buf[j++] = '(';
   for( ; *text; text++)
   {
      c = (unsigned char)*text;
      if(j > 80)
      {
         buf[j] = '\0';
         Put(buf);
         j = 0;
      }
      if(c == '(' || c == ')' || c == '\\')
      {
         buf[j++] = '\\';
         buf[j++] = c;
      }
      else if(c >= 0x20 && c < 0x7F)
         buf[j++] = c;
      else
      {
         sprintf(buf+j,"\\%03o",(int)c);
         j += 4;
      }
   }
   buf[j++] = ')';
   buf[j]   = '\0';
   Put(buf);
}

/* The runs of a label, inside BT ... ET, in the font set before          */
static void PutText(char *text)
{
   PDFRUN run;
   int    pos  = 0,
          font = PDFFontNum;
   double size = PDFTextHeight,
          rise = 0.0;

   while(NextRun(text, &pos, &run))
   {
      if(!run.text[0]) continue;
      if(run.font != font || run.size != size)
      {
         PDFUsed[run.font] = 1;
         sprintf(PDF_pbuf,"/F%d %.3f Tf\n",run.font,run.size);
         Put(PDF_pbuf);
         font = run.font;
         size = run.size;
      }
      if(run.rise != rise)
      {
         sprintf(PDF_pbuf,"%.3f Ts\n",run.rise);
         Put(PDF_pbuf);
         rise = run.rise;
      }
      PutString(run.text);
      Put(" Tj\n");
   }
}

/* Text in the current font and pen colour, its baseline at x,y (pt);
   anchor 0: start, 1: middle, 2: end; vertical: reading up the page.
   Takes in its area.                                                      */
static void WriteText(double x, double y, int anchor, int vertical,
                      char *label)
{
   double width = TextWidth(label, PDFTextHeight),
          start;

   if(anchor == 1)      start = -width / 2.0;
   else if(anchor == 2) start = -width;
   else                 start = 0.0;

   PDFStroke();
   FillState(PDFRGB);
   PDFUsed[PDFFontNum] = 1;
   sprintf(PDF_pbuf,"BT\n/F%d %.3f Tf\n",PDFFontNum,PDFTextHeight);
   Put(PDF_pbuf);
   if(vertical)
   {
      sprintf(PDF_pbuf,"0 1 -1 0 %.3f %.3f Tm\n",x,y+start);
      Limits(x - PDFTextHeight,       y + start);
      Limits(x + PDFTextHeight * 0.3, y + start + width);
   }
   else
   {
      sprintf(PDF_pbuf,"%.3f %.3f Td\n",x+start,y);
      Limits(x + start,         y - PDFTextHeight * 0.3);
      Limits(x + start + width, y + PDFTextHeight);
   }
   Put(PDF_pbuf);
   PutText(label);
   Put("ET\n");
}

/***************************************************************************/
/*>int PDFLText(double X, double Y, char *label)
   ---------------------------------------------
   Left justified text, its baseline at Y (as PSLText())
   11.12.26 Original
*/
int PDFLText(double X,
             double Y,
             char   *label)
{
   WriteText(PDFX(X), PDFY(Y), 0, 0, label);
   return(0);
}

/***************************************************************************/
/*>int PDFLCText(double X, double Y, char *label)
   ----------------------------------------------
   Left justified text, centred on Y (as PSLCText())
   11.12.26 Original
*/
int PDFLCText(double X,
              double Y,
              char   *label)
{
   WriteText(PDFX(X), PDFY(Y) - PDFTextHeight / 2.0 + 2.0, 0, 0, label);
   return(0);
}

/***************************************************************************/
/*>int PDFROffText(double X, double Y, double offset, char *label)
   ---------------------------------------------------------------
   Right justified text, centred on Y, offset along x by offset points
   (as PSROffText(): y-axis labels)
   11.12.26 Original
*/
int PDFROffText(double X,
                double Y,
                double offset,
                char   *label)
{
   WriteText(PDFX(X) - 4.0 + offset, PDFY(Y) - PDFTextHeight / 2.0 + 2.0,
             2, 0, label);
   return(0);
}

/***************************************************************************/
/*>int PDFCTText(double X, double Y, double Offset, char *label)
   -------------------------------------------------------------
   Centred text with X,Y its top centre, lowered by -Offset points (as
   PSCTText(): x-axis labels and title)
   11.12.26 Original
*/
int PDFCTText(double X,
              double Y,
              double Offset,
              char   *label)
{
   while(*label == ' ') label++;
   WriteText(PDFX(X), PDFY(Y) - PDFTextHeight + Offset, 1, 0, label);
   return(0);
}

/***************************************************************************/
/*>int PDFCBText(double X, double Y, double Offset, char *label)
   -------------------------------------------------------------
   Centred text with X,Y its bottom centre, lowered by Offset times the
   text height (as PSCBText())
   11.12.26 Original
*/
int PDFCBText(double X,
              double Y,
              double Offset,
              char   *label)
{
   while(*label == ' ') label++;
   WriteText(PDFX(X), PDFY(Y) - 2.0 - PDFTextHeight * Offset, 1, 0, label);
   return(0);
}

/***************************************************************************/
/*>int PDFVText(double x, double y, double xoff, char *text, char *font,
                double size, char *label, char *lfont, double lsize)
   ---------------------------------------------------------------------
   Text reading up the page, centred on y, to the left of x by the width
   of label (in lfont at lsize), 5 points and -xoff points (as PSVText():
   the y-axis title). Leaves the font as font at size.
   11.12.26 Original
*/
int PDFVText(double x,
             double y,
             double xoff,
             char   *text,
             char   *font,
             double size,
             char   *label,
             char   *lfont,
             double lsize)
{
   double sx;

   PDFFont(lfont, lsize);
   sx = PDFX(x) - TextWidth(label, lsize) - 5.0 + xoff;

   PDFFont(font, size);
   WriteText(sx, PDFY(y), 1, 1, text);
   return(0);
}

/***************************************************************************/
/* A circle's path, or an arc's: centre xc,yc, radius rad (pt), from start
   to end degrees anticlockwise, in Bezier curves of at most 90 degrees;
   starting with a move to its start if moveto, else a line to it          */
static void ArcPath(double xc, double yc, double rad, double start,
                    double end, int moveto)
{
   double sweep = end - start,
          a0, a1, k, step;
   int    n, i;

   while(sweep < 0.0)   sweep += 360.0;
   while(sweep > 360.0) sweep -= 360.0;
   if(sweep == 0.0 && end != start) sweep = 360.0;

   n    = (int)ceil(sweep / 90.0);
   if(n < 1) n = 1;
   step = sweep / n;

   a0 = PI * start / 180.0;
   sprintf(PDF_pbuf,"%.3f %.3f %c\n",xc + rad*cos(a0), yc + rad*sin(a0),
           moveto ? 'm' : 'l');
   Put(PDF_pbuf);
   for(i=0; i<n; i++)
   {
      a1 = a0 + PI * step / 180.0;
      k  = 4.0 / 3.0 * tan((a1 - a0) / 4.0);
      sprintf(PDF_pbuf,"%.3f %.3f %.3f %.3f %.3f %.3f c\n",
              xc + rad * (cos(a0) - k * sin(a0)),
              yc + rad * (sin(a0) + k * cos(a0)),
              xc + rad * (cos(a1) + k * sin(a1)),
              yc + rad * (sin(a1) - k * cos(a1)),
              xc + rad * cos(a1),
              yc + rad * sin(a1));
      Put(PDF_pbuf);
      a0 = a1;
   }
}

/***************************************************************************/
/*>int PDFMark(double X, double Y, int mark, double dpsize)
   --------------------------------------------------------
   A data point mark, as PSMark(): open marks drawn in the pen's line,
   filled ones in its colour
   11.12.26 Original
*/
int PDFMark(double X,
            double Y,
            int    mark,
            double dpsize)
{
   double x = PDFX(X),
          y = PDFY(Y),
          s = dpsize / 4.0;   /* Half the mark's width (as PSMark())       */
   int    filled = 0;

   if(mark <= 0 || mark > 12) return(0);
   PDFStroke();

   switch(mark)
   {
   case 3:  case 5:  case 7:  case 9:  case 11:
      filled = 1;
      FillState(PDFRGB);
      break;
   default:
      StrokeState();
      break;
   }

   switch(mark)
   {
   case 1:                             /* Cross                            */
      sprintf(PDF_pbuf,"%.3f %.3f m %.3f %.3f l %.3f %.3f m %.3f %.3f l\n",
              x-s, y-s, x+s, y+s, x+s, y-s, x-s, y+s);
      break;
   case 2:                             /* Open square                      */
   case 3:                             /* Filled square                    */
      sprintf(PDF_pbuf,"%.3f %.3f %.3f %.3f re\n",x-s, y-s, 2.0*s, 2.0*s);
      break;
   case 4:                             /* Open circle                      */
   case 5:                             /* Filled circle                    */
      PDF_pbuf[0] = '\0';
      ArcPath(x, y, s, 0.0, 360.0, 1);
      break;
   case 6:                             /* Open diamond                     */
   case 7:                             /* Filled diamond                   */
      sprintf(PDF_pbuf,"%.3f %.3f m %.3f %.3f l %.3f %.3f l %.3f %.3f l\n",
              x-s, y, x, y+s, x+s, y, x, y-s);
      break;
   case 8:                             /* Open triangle                    */
   case 9:                             /* Filled triangle                  */
      sprintf(PDF_pbuf,"%.3f %.3f m %.3f %.3f l %.3f %.3f l\n",
              x-s, y-s, x, y+s, x+s, y-s);
      break;
   case 10:                            /* Open inverted triangle           */
   case 11:                            /* Filled inverted triangle         */
      sprintf(PDF_pbuf,"%.3f %.3f m %.3f %.3f l %.3f %.3f l\n",
              x-s, y+s, x, y-s, x+s, y+s);
      break;
   case 12:                            /* Plus sign                        */
      sprintf(PDF_pbuf,"%.3f %.3f m %.3f %.3f l %.3f %.3f m %.3f %.3f l\n",
              x-s, y, x+s, y, x, y-s, x, y+s);
      break;
   }
   Put(PDF_pbuf);
   if(filled)                       Put("h f\n");
   else if(mark == 1 || mark == 12) Put("S\n");
   else                             Put("h S\n");

   Limits(x-s, y-s);
   Limits(x+s, y+s);
   return(0);
}

/***************************************************************************/
/* Hatching (patterns 1-6, as PSHatchBox()) over x1,y1 to x2,y2 (pt), in
   the pen colour, clipped to the path already given (which this ends)    */
static void Hatch(double x1, double y1, double x2, double y2, int pattern)
{
   double s = PDFHatchSpace,
          c, t;

   if(x1 > x2) { t = x1; x1 = x2; x2 = t; }
   if(y1 > y2) { t = y1; y1 = y2; y2 = t; }

   /* The path given is the clipping path                                 */
   Put("W n\n");
   sprintf(PDF_pbuf,"%.3f w\n",PDFHatchThick);
   Put(PDF_pbuf);
   PDFGS.thick = PDFHatchThick;
   sprintf(PDF_pbuf,"%.3f %.3f %.3f RG\n[] 0 d\n0 J\n",
           ((PDFRGB >> 16) & 0xFF) / 255.0,
           ((PDFRGB >>  8) & 0xFF) / 255.0,
           ( PDFRGB        & 0xFF) / 255.0);
   Put(PDF_pbuf);

   /* Up slanting: y = x + c, spaced s apart along x                      */
   if(pattern == 1 || pattern == 5)
   {
      for(c = y1 - x2; c <= y2 - x1; c += s)
      {
         sprintf(PDF_pbuf,"%.3f %.3f m %.3f %.3f l\n",x1,x1+c,x2,x2+c);
         Put(PDF_pbuf);
      }
   }
   /* Down slanting: y = c - x                                            */
   if(pattern == 2 || pattern == 5)
   {
      for(c = x1 + y1; c <= x2 + y2; c += s)
      {
         sprintf(PDF_pbuf,"%.3f %.3f m %.3f %.3f l\n",x1,c-x1,x2,c-x2);
         Put(PDF_pbuf);
      }
   }
   /* Horizontal                                                          */
   if(pattern == 3 || pattern == 6)
   {
      for(c = y1; c <= y2; c += s)
      {
         sprintf(PDF_pbuf,"%.3f %.3f m %.3f %.3f l\n",x1,c,x2,c);
         Put(PDF_pbuf);
      }
   }
   /* Vertical                                                            */
   if(pattern == 4 || pattern == 6)
   {
      for(c = x1; c <= x2; c += s)
      {
         sprintf(PDF_pbuf,"%.3f %.3f m %.3f %.3f l\n",c,y1,c,y2);
         Put(PDF_pbuf);
      }
   }
   Put("S\n");
}

/* The shade of grey of a fill pattern (1-6, as AMSetPattern() for PS)    */
static double GreyOf(int pattern)
{
   static double grey[7] = {0.0, 0.833, 0.667, 0.500, 0.333, 0.167, 0.0};

   if(pattern < 0 || pattern > 6) pattern = 0;
   return(grey[pattern]);
}

/* The colour of a grey                                                    */
#define GREYRGB(g) ((unsigned long)((g)*255.0+0.5) * 0x010101UL)

/***************************************************************************/
/*>int PDFFillRect(double x1, double y1, double x2, double y2, int pattern,
                   int hatching)
   ------------------------------------------------------------------------
   Fills a rectangle (a bar): white for pattern 0, else hatched or a
   shade of grey, as AMRect() does for PostScript. The outline is drawn
   separately.
   11.12.26 Original
*/
int PDFFillRect(double x1,
                double y1,
                double x2,
                double y2,
                int    pattern,
                int    hatching)
{
   double   xa = PDFX(x1), ya = PDFY(y1),
            xb = PDFX(x2), yb = PDFY(y2);
   PDFSTATE save;

   PDFStroke();
   if(pattern && hatching)
   {
      /* A white box, then the hatching over it                           */
      FillState(0xFFFFFFUL);
      sprintf(PDF_pbuf,"%.3f %.3f %.3f %.3f re f\n",xa,ya,xb-xa,yb-ya);
      Put(PDF_pbuf);
      SaveState(&save);
      sprintf(PDF_pbuf,"%.3f %.3f %.3f %.3f re\n",xa,ya,xb-xa,yb-ya);
      Put(PDF_pbuf);
      Hatch(xa, ya, xb, yb, pattern);
      RestoreState(&save);
   }
   else
   {
      FillState(pattern ? GREYRGB(GreyOf(pattern)) : 0xFFFFFFUL);
      sprintf(PDF_pbuf,"%.3f %.3f %.3f %.3f re f\n",xa,ya,xb-xa,yb-ya);
      Put(PDF_pbuf);
   }

   Limits(xa, ya);
   Limits(xb, yb);
   return(0);
}

/* The path of a pie slice: centre xc,yc and radius rad (pt), from start
   to end degrees anticlockwise, closed at the centre                     */
static void WedgePath(double xc, double yc, double rad, double start,
                      double end)
{
   double sweep = end - start;

   while(sweep < 0.0)   sweep += 360.0;
   while(sweep > 360.0) sweep -= 360.0;

   if(sweep >= 359.999 || (sweep == 0.0 && end != start))
   {
      ArcPath(xc, yc, rad, start, start + 360.0, 1);   /* The whole circle */
   }
   else
   {
      sprintf(PDF_pbuf,"%.3f %.3f m\n",xc,yc);
      Put(PDF_pbuf);
      ArcPath(xc, yc, rad, start, end, 0);
   }
   Put("h\n");
}

/***************************************************************************/
/*>int PDFWedge(double xc, double yc, double rad, double start, double end,
                int pattern, int hatching)
   ------------------------------------------------------------------------
   A pie slice: centre xc,yc, radius rad (a fraction of the plot's width)
   from start to end degrees anticlockwise. Filled if pattern is not 0
   (hatched or grey, as AMWedge() for PostScript), then outlined in the
   pen's line.
   11.12.26 Original
*/
int PDFWedge(double xc,
             double yc,
             double rad,
             double start,
             double end,
             int    pattern,
             int    hatching)
{
   double   x = PDFX(xc),
            y = PDFY(yc),
            r = rad * PDFxpic * 72.0;
   PDFSTATE save;

   PDFStroke();
   if(pattern)
   {
      if(hatching)
      {
         FillState(0xFFFFFFUL);
         WedgePath(x, y, r, start, end);
         Put("f\n");
         SaveState(&save);
         WedgePath(x, y, r, start, end);
         Hatch(x - r, y - r, x + r, y + r, pattern);
         RestoreState(&save);
      }
      else
      {
         FillState(GREYRGB(GreyOf(pattern)));
         WedgePath(x, y, r, start, end);
         Put("f\n");
      }
   }

   StrokeState();
   WedgePath(x, y, r, start, end);
   Put("S\n");

   Limits(x - r, y - r);
   Limits(x + r, y + r);
   return(0);
}
