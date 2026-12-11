/****************************************************************************

   Program:    AMPlot2
   File:       svg.c

   Version:    V1.0
   Date:       11.12.26
   Function:   SVG (Scalable Vector Graphics) plotting routines

   Copyright:  SciTech Software 1992
   Author:     Dr. Andrew C. R. Martin

*****************************************************************************

   This program is copyright. Any copying without the permission of
   SciTech Software is illegal.

*****************************************************************************

   Description:
   ============
   Writes a plot as an SVG file. The routines mirror the PostScript ones
   (psroutines.c): positions are given from 0.0 to 1.0 across the plot,
   which is xpicsize by ypicsize inches; offsets, sizes and thicknesses
   are in points. The SVG's units are points, with y down the page.

   SVG has nothing like PostScript's stringwidth, so where text must be
   placed by its width (the y-axis title) the width is estimated from
   the characters. The picture's size is the area everything was drawn
   in (text estimated the same way), worked out as the plot is written:
   SVGInit() leaves room at the start of the file for the <svg> tag,
   which SVGEnd() then writes there.

   Lines are collected as one <path> until SVGStroke(); its colour,
   thickness, dashes and line ends are those current when it is
   stroked, as in PostScript. Writing anything else (text, a mark, a
   fill) first strokes the path so far.

   Text: the control codes of PSShowText() are handled: \c a Greek
   character (the alternate font; when that is Symbol, the Greek letter
   itself), ^c or ^{text} raised, _c or _{text} lowered. Characters
   above 127 are written as character references (Latin-1).

*****************************************************************************

   Usage:
   ======
   SVGInit(fh, ...) with an open AmigaDOS file, then the drawing
   routines, then SVGEnd() before closing the file.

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
#include "svg.h"
#include "mylib:myio.h"       /* myputs()                                  */

/***************************************************************************/
/* Defines
*/
#define SVG_HDRLEN   400      /* Room kept for the <svg> tag and background */
#define SVG_PAD      4.0      /* Margin round the drawing (pt)             */
#define SVG_MAXTEXT  160

#ifndef PI
#define PI 3.14159265358979323846
#endif

/***************************************************************************/
/* Statics
*/
static struct FileHandle *SVGFile = NULL;
static char    SVG_pbuf[512];
static double  SVGxpic       = 5.0,      /* Plot size (inches)             */
               SVGypic       = 5.0,
               SVGHatchSpace = 2.0,      /* Hatching (pt)                  */
               SVGHatchThick = 0.5,
               SVGThickness  = 1.0,      /* Line thickness (pt)            */
               SVGLastX      = 0.0,      /* Current point (SVG units)      */
               SVGLastY      = 0.0,
               SVGTextHeight = 10.0,
               SVGXMin, SVGXMax,         /* Area drawn in (SVG units)      */
               SVGYMin, SVGYMax;
static unsigned long SVGRGB  = 0;        /* Pen colour 0xRRGGBB            */
static int     SVGPathOpen   = 0,        /* A <path> is being written      */
               SVGPathPoints = 0,        /* Points on this line of it      */
               SVGCap        = 0,        /* 0: butt, 1: round, 2: square   */
               SVGGotLimits  = 0,
               SVGNextId     = 0,        /* For hatch pattern ids          */
               SVGAltSymbol  = 1;        /* Alternate font is Symbol       */
static long    SVGHdrPos     = 0;        /* Where the <svg> tag goes       */
static char    SVGDash[40]   = "",       /* Dash pattern, "" for none      */
               SVGFamily[160],           /* Current font                   */
               SVGWeight[8],
               SVGStyle[10],
               SVGAltFamily[160];

extern char    *SimplifyText(char *text);

/***************************************************************************/
/* Prototypes of static functions
*/
static double SVGX(double X);
static double SVGY(double Y);
static void   Limits(double x, double y);
static void   TextLimits(double x, double y, double width, double size,
                         int anchor);
static double CharWidth(int c);
static double EstWidth(char *text, double size);
static void   StrokeAttrs(void);
static void   FillColour(unsigned long rgb);
static void   ColourStr(char *buf, unsigned long rgb);
static void   PutEscaped(char *text);
static void   PutText(char *text);
static int    GreekChar(int c);
static void   FontAttrs(char *psname, char *family, char *weight,
                        char *style);
static void   WriteText(double x, double y, int anchor, double rotate,
                        char *label);
static int    HatchDef(int pattern);
static void   WedgePath(double xc, double yc, double rad, double start,
                        double end);

/***************************************************************************/
/*>int SVGInit(struct FileHandle *fh, char *FName, char *creator,
               double xpicsize, double ypicsize, double hatchspace,
               double hatchthick, char *AltFont)
   ---------------------------------------------------------------------
   Starts the SVG file: the XML declaration, then room for the <svg> tag
   which SVGEnd() writes when the picture's size is known.
   11.12.26 Original
*/
int SVGInit(struct FileHandle *fh,
            char   *FName,
            char   *creator,
            double xpicsize,
            double ypicsize,
            double hatchspace,
            double hatchthick,
            char   *AltFont)
{
   int  i;
   char alt[40];

   SVGFile       = fh;
   SVGxpic       = xpicsize;
   SVGypic       = ypicsize;
   SVGHatchSpace = (hatchspace > 0.1 ? hatchspace : 0.1);
   SVGHatchThick = hatchthick;
   SVGThickness  = 1.0;
   SVGRGB        = 0;
   SVGPathOpen   = 0;
   SVGCap        = 0;
   SVGGotLimits  = 0;
   SVGNextId     = 0;
   SVGDash[0]    = '\0';
   SVGTextHeight = 10.0;
   FontAttrs("Times-Roman", SVGFamily, SVGWeight, SVGStyle);

   /* The alternate (`Greek') font */
   for(i=0; AltFont[i] && i<39; i++) alt[i] = tolower(AltFont[i]);
   alt[i] = '\0';
   SVGAltSymbol = !strncmp(alt, "symbol", 6);
   {
      char weight[8], style[10];
      FontAttrs(AltFont, SVGAltFamily, weight, style);
   }

   myputs(SVGFile,"<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"no\"?>\n");
   myputs(SVGFile,"<!-- Creator: ");
   PutEscaped(creator);
   myputs(SVGFile," -->\n");

   /* Room for the <svg> tag: spaces for now                               */
   SVGHdrPos = Seek((BPTR)SVGFile, 0L, OFFSET_CURRENT);
   for(i=0; i<SVG_HDRLEN; i+=40)
      myputs(SVGFile,"                                        ");
   myputs(SVGFile,"\n<title>");
   PutEscaped(FName);
   myputs(SVGFile,"</title>\n");

   return(0);
}

/***************************************************************************/
/*>int SVGEnd(void)
   ----------------
   Ends the SVG and writes the <svg> tag, sized to what was drawn, with a
   white background, in the room SVGInit() left for it.
   11.12.26 Original
*/
int SVGEnd(void)
{
   char   tag[SVG_HDRLEN+1];
   double x, y, w, h;
   int    len;

   SVGStroke();
   myputs(SVGFile,"</svg>\n");

   if(!SVGGotLimits)
   {
      SVGXMin = SVGYMin = 0.0;
      SVGXMax = SVGYMax = 1.0;
   }
   x = SVGXMin - SVG_PAD;
   y = SVGYMin - SVG_PAD;
   w = SVGXMax - SVGXMin + 2.0 * SVG_PAD;
   h = SVGYMax - SVGYMin + 2.0 * SVG_PAD;

   sprintf(tag,"<svg xmlns=\"http://www.w3.org/2000/svg\" version=\"1.1\" \
width=\"%.2fpt\" height=\"%.2fpt\" viewBox=\"%.2f %.2f %.2f %.2f\">\n\
<rect x=\"%.2f\" y=\"%.2f\" width=\"%.2f\" height=\"%.2f\" fill=\"#ffffff\"/>",
           w, h, x, y, w, h, x, y, w, h);
   len = strlen(tag);
   while(len < SVG_HDRLEN) tag[len++] = ' ';
   tag[SVG_HDRLEN] = '\0';

   if(Seek((BPTR)SVGFile, SVGHdrPos, OFFSET_BEGINNING) < 0)
      return(1);
   Write((BPTR)SVGFile, tag, (LONG)SVG_HDRLEN);
   Seek((BPTR)SVGFile, 0L, OFFSET_END);

   return(0);
}

/***************************************************************************/
/* Positions: 0.0 to 1.0 across the plot to SVG units (points, y down)    */
static double SVGX(double X)
{
   return(X * SVGxpic * 72.0);
}

static double SVGY(double Y)
{
   return(-Y * SVGypic * 72.0);
}

/* Extend the area drawn in to take in x,y (SVG units)                     */
static void Limits(double x, double y)
{
   if(!SVGGotLimits)
   {
      SVGXMin = SVGXMax = x;
      SVGYMin = SVGYMax = y;
      SVGGotLimits = 1;
      return;
   }
   if(x < SVGXMin) SVGXMin = x;
   if(x > SVGXMax) SVGXMax = x;
   if(y < SVGYMin) SVGYMin = y;
   if(y > SVGYMax) SVGYMax = y;
}

/* The area of a line of text at baseline x,y; anchor 0: start, 1: middle,
   2: end                                                                  */
static void TextLimits(double x, double y, double width, double size,
                       int anchor)
{
   if(anchor == 1)      x -= width / 2.0;
   else if(anchor == 2) x -= width;
   Limits(x,         y - size);
   Limits(x + width, y + size * 0.3);
}

/* A character's width as a fraction of the font size (an estimate)       */
static double CharWidth(int c)
{
   if(c == ' ' || c == '.' || c == ',' || c == ':' || c == ';' ||
      c == '\'' || c == '!' || c == '|')
      return(0.25);
   if(c == '-' || c == '(' || c == ')' || c == '[' || c == ']')
      return(0.33);
   if(c == 'i' || c == 'j' || c == 'l' || c == 't' || c == 'f' ||
      c == 'I' || c == 'r')
      return(0.3);
   if(c == 'm' || c == 'w' || c == 'M' || c == 'W')
      return(0.8);
   if(isdigit(c))
      return(0.5);
   if(isupper(c))
      return(0.67);
   return(0.5);
}

/* The width of text (control codes taken out) in points                   */
static double EstWidth(char *text, double size)
{
   double width = 0.0;
   char   *p;

   for(p = SimplifyText(text); *p; p++)
      width += CharWidth((unsigned char)*p);
   return(width * size);
}

/* #rrggbb                                                                 */
static void ColourStr(char *buf, unsigned long rgb)
{
   sprintf(buf,"#%02lx%02lx%02lx",
           (rgb >> 16) & 0xFFUL, (rgb >> 8) & 0xFFUL, rgb & 0xFFUL);
}

/* fill="#rrggbb" stroke="none"                                            */
static void FillColour(unsigned long rgb)
{
   char col[10];
   ColourStr(col, rgb);
   sprintf(SVG_pbuf," fill=\"%s\" stroke=\"none\"",col);
   myputs(SVGFile,SVG_pbuf);
}

/* The pen's line: colour, thickness, dashes and line ends                 */
static void StrokeAttrs(void)
{
   char col[10];

   ColourStr(col, SVGRGB);
   sprintf(SVG_pbuf," fill=\"none\" stroke=\"%s\" stroke-width=\"%.3f\"",
           col, SVGThickness);
   myputs(SVGFile,SVG_pbuf);
   if(SVGDash[0])
   {
      sprintf(SVG_pbuf," stroke-dasharray=\"%s\"",SVGDash);
      myputs(SVGFile,SVG_pbuf);
   }
   if(SVGCap == 1)      myputs(SVGFile," stroke-linecap=\"round\"");
   else if(SVGCap == 2) myputs(SVGFile," stroke-linecap=\"square\"");
}

/***************************************************************************/
/*>int SVGMove(double X, double Y)
   -------------------------------
   Move to X,Y: a new part of the current path.
   11.12.26 Original
*/
int SVGMove(double X,
            double Y)
{
   SVGLastX = SVGX(X);
   SVGLastY = SVGY(Y);
   if(!SVGPathOpen)
   {
      myputs(SVGFile,"<path d=\"");
      SVGPathOpen   = 1;
      SVGPathPoints = 0;
   }
   else
      myputs(SVGFile," ");
   sprintf(SVG_pbuf,"M%.3f %.3f",SVGLastX,SVGLastY);
   myputs(SVGFile,SVG_pbuf);
   Limits(SVGLastX,SVGLastY);
   return(0);
}

/* A line to x,y (SVG units) on the path, opened at the current point if
   need be                                                                 */
static void LineTo(double x, double y)
{
   if(!SVGPathOpen)
   {
      sprintf(SVG_pbuf,"<path d=\"M%.3f %.3f",SVGLastX,SVGLastY);
      myputs(SVGFile,SVG_pbuf);
      SVGPathOpen   = 1;
      SVGPathPoints = 0;
   }
   if(++SVGPathPoints >= 6)
   {
      myputs(SVGFile,"\n");
      SVGPathPoints = 0;
   }
   sprintf(SVG_pbuf," L%.3f %.3f",x,y);
   myputs(SVGFile,SVG_pbuf);
   SVGLastX = x;
   SVGLastY = y;
   Limits(x,y);
}

/***************************************************************************/
/*>int SVGDraw(double X, double Y)
   -------------------------------
   Draw to X,Y
   11.12.26 Original
*/
int SVGDraw(double X,
            double Y)
{
   LineTo(SVGX(X), SVGY(Y));
   return(0);
}

/***************************************************************************/
/*>int SVGDrawRel(double X, double Y)
   ----------------------------------
   Draw X,Y (points; Y up) from the current point
   11.12.26 Original
*/
int SVGDrawRel(double X,
               double Y)
{
   LineTo(SVGLastX + X, SVGLastY - Y);
   return(0);
}

/***************************************************************************/
/*>int SVGStroke(void)
   -------------------
   Draws the current path in the pen's line, and starts a new one.
   11.12.26 Original
*/
int SVGStroke(void)
{
   if(SVGPathOpen)
   {
      myputs(SVGFile,"\"");
      StrokeAttrs();
      myputs(SVGFile,"/>\n");
      SVGPathOpen = 0;
   }
   return(0);
}

/***************************************************************************/
/*>int SVGThick(double thickness)
   ------------------------------
   Set the line thickness (pt)
   11.12.26 Original
*/
int SVGThick(double thickness)
{
   SVGThickness = thickness;
   return(0);
}

/***************************************************************************/
/*>int SVGColour(unsigned long rgb)
   --------------------------------
   Set the pen colour (0xRRGGBB): lines, marks, text and hatching are
   drawn in it. Black to start with.
   11.12.26 Original
*/
int SVGColour(unsigned long rgb)
{
   SVGRGB = rgb & 0xFFFFFFUL;
   return(0);
}

/***************************************************************************/
/*>int SVGSetDash(char *linepatt)
   ------------------------------
   Set a dash pattern: lengths in points, as for PSSetDash()
   11.12.26 Original
*/
int SVGSetDash(char *linepatt)
{
   strncpy(SVGDash, linepatt, 39);
   SVGDash[39] = '\0';
   return(0);
}

/***************************************************************************/
/*>int SVGClearDash(void)
   ----------------------
   Solid lines
   11.12.26 Original
*/
int SVGClearDash(void)
{
   SVGDash[0] = '\0';
   return(0);
}

/***************************************************************************/
/*>int SVGLineCap(int cap)
   -----------------------
   Line ends, as PostScript's setlinecap: 0 butt, 1 round, 2 square
   11.12.26 Original
*/
int SVGLineCap(int cap)
{
   SVGCap = cap;
   return(0);
}

/***************************************************************************/
/* The CSS font family, weight and style for a PostScript font name: the
   standard fonts by name, with the URW fonts made to match them (as
   Ghostscript has) and common equivalents, then the generic family    */
static void FontAttrs(char *psname,
                      char *family,
                      char *weight,
                      char *style)
{
   static char *fonts[][2] =
   {  {"helvetica-narrow", "'Helvetica Narrow', 'Arial Narrow', 'Nimbus Sans Narrow', sans-serif"},
      {"helvetica",        "Helvetica, Arial, 'Nimbus Sans', sans-serif"},
      {"times",            "Times, 'Times New Roman', 'Nimbus Roman', serif"},
      {"courier",          "Courier, 'Courier New', 'Nimbus Mono PS', monospace"},
      {"avantgarde",       "'ITC Avant Garde Gothic', 'URW Gothic', sans-serif"},
      {"bookman",          "'ITC Bookman', 'URW Bookman', serif"},
      {"newcenturyschlbk", "'New Century Schoolbook', 'Century Schoolbook', C059, serif"},
      {"palatino",         "Palatino, 'Palatino Linotype', P052, serif"},
      {"symbol",           "Symbol, 'Standard Symbols PS'"},
      {"zapfchancery",     "'ITC Zapf Chancery', Z003, cursive"},
      {"zapfdingbats",     "'ITC Zapf Dingbats', D050000L"},
      {NULL,               NULL}
   };
   char   lower[80],
          *rest;
   int    i;

   for(i=0; psname[i] && i<79; i++) lower[i] = tolower(psname[i]);
   lower[i] = '\0';

   rest = NULL;
   for(i=0; fonts[i][0]; i++)
   {
      if(!strncmp(lower, fonts[i][0], strlen(fonts[i][0])))
      {
         strcpy(family, fonts[i][1]);
         rest = lower + strlen(fonts[i][0]);
         break;
      }
   }
   if(rest == NULL)
   {
      /* Not a standard font: its name up to the style                     */
      char *p;
      int  n;
      for(p = psname; *p && *p != '-'; p++) ;
      n = p - psname;
      if(n > 100) n = 100;
      family[0] = '\'';
      strncpy(family+1, psname, n);
      family[n+1] = '\0';
      strcat(family, "', serif");
      rest = lower + n;
   }

   strcpy(weight, "normal");
   strcpy(style,  "normal");
   if(strstr(rest, "bold"))       strcpy(weight, "bold");
   else if(strstr(rest, "demi"))  strcpy(weight, "600");
   else if(strstr(rest, "light")) strcpy(weight, "300");
   if(strstr(rest, "italic"))     strcpy(style,  "italic");
   else if(strstr(rest, "oblique")) strcpy(style, "oblique");
}

/***************************************************************************/
/*>int SVGFont(char *fontname, double size)
   ----------------------------------------
   Set the font (a PostScript name) and size (pt)
   11.12.26 Original
*/
int SVGFont(char   *fontname,
            double size)
{
   FontAttrs(fontname, SVGFamily, SVGWeight, SVGStyle);
   SVGTextHeight = size;
   return(0);
}

/***************************************************************************/
/* Text with & < > " escaped and characters above 127 (Latin-1) as
   character references                                                    */
static void PutEscaped(char *text)
{
   char buf[80];
   int  j = 0;
   unsigned char c;

   for( ; *text; text++)
   {
      c = (unsigned char)*text;
      if(j > 70)
      {
         buf[j] = '\0';
         myputs(SVGFile,buf);
         j = 0;
      }
      if(c == '&')      { strcpy(buf+j,"&amp;");  j += 5; }
      else if(c == '<') { strcpy(buf+j,"&lt;");   j += 4; }
      else if(c == '>') { strcpy(buf+j,"&gt;");   j += 4; }
      else if(c == '"') { strcpy(buf+j,"&quot;"); j += 6; }
      else if(c >= 0xA0)
      {
         sprintf(buf+j,"&#%d;",(int)c);
         j += strlen(buf+j);
      }
      else if(c >= 0x20 && c < 0x7F)
         buf[j++] = c;
   }
   buf[j] = '\0';
   myputs(SVGFile,buf);
}

/* A character of the Symbol font as Unicode (Greek letters), or 0        */
static int GreekChar(int c)
{
   static int upper[26] =
   {  0x391, 0x392, 0x3A7, 0x394, 0x395, 0x3A6, 0x393, 0x397, 0x399,
      0x3D1, 0x39A, 0x39B, 0x39C, 0x39D, 0x39F, 0x3A0, 0x398, 0x3A1,
      0x3A3, 0x3A4, 0x3A5, 0x3C2, 0x3A9, 0x39E, 0x3A8, 0x396
   };
   static int lower[26] =
   {  0x3B1, 0x3B2, 0x3C7, 0x3B4, 0x3B5, 0x3C6, 0x3B3, 0x3B7, 0x3B9,
      0x3D5, 0x3BA, 0x3BB, 0x3BC, 0x3BD, 0x3BF, 0x3C0, 0x3B8, 0x3C1,
      0x3C3, 0x3C4, 0x3C5, 0x3D6, 0x3C9, 0x3BE, 0x3C8, 0x3B6
   };

   if(c >= 'A' && c <= 'Z') return(upper[c-'A']);
   if(c >= 'a' && c <= 'z') return(lower[c-'a']);
   return(0);
}

/* The text of a <text>: its control codes (as PSShowText()) as <tspan>s */
static void PutText(char *text)
{
   char   buffer[SVG_MAXTEXT+1];
   int    i, j, n, g, kind;
   double pend = 0.0,               /* Baseline shift still to undo       */
          small = SVGTextHeight / 1.5;

   n = strlen(text);
   for(i=0; i<n; i++)
   {
      if(text[i] == '\\' && i+1 < n)               /* Greek                */
      {
         char c[2];

         i++;
         g = SVGAltSymbol ? GreekChar((unsigned char)text[i]) : 0;
         if(g)
         {
            /* The Greek letter itself, in the current font                */
            if(pend != 0.0)
               sprintf(SVG_pbuf,"<tspan dy=\"%.3f\">&#x%X;</tspan>",pend,g);
            else
               sprintf(SVG_pbuf,"&#x%X;",g);
            myputs(SVGFile,SVG_pbuf);
         }
         else
         {
            /* The character in the alternate font                         */
            if(pend != 0.0)
               sprintf(SVG_pbuf,"<tspan dy=\"%.3f\" font-family=\"",pend);
            else
               strcpy(SVG_pbuf,"<tspan font-family=\"");
            myputs(SVGFile,SVG_pbuf);
            myputs(SVGFile,SVGAltFamily);
            myputs(SVGFile,"\">");
            c[0] = text[i];
            c[1] = '\0';
            PutEscaped(c);
            myputs(SVGFile,"</tspan>");
         }
         pend = 0.0;
         continue;
      }

      if((text[i] == '^' || text[i] == '_') && i+1 < n)
      {
         double shift;
         kind = text[i];
         j = 0;
         if(text[++i] == '{')
         {
            while(++i < n && text[i] != '}' && j < SVG_MAXTEXT)
               buffer[j++] = text[i];
         }
         else
            buffer[j++] = text[i];
         buffer[j] = '\0';
         if(!j) continue;

         /* As PostScript's raise and lower: smaller, up half the text
            height or down a quarter of it                                 */
         shift = (kind == '^') ? -SVGTextHeight / 2.0 : SVGTextHeight / 4.0;
         sprintf(SVG_pbuf,"<tspan dy=\"%.3f\" font-size=\"%.3f\">",
                 pend + shift, small);
         myputs(SVGFile,SVG_pbuf);
         PutEscaped(buffer);
         myputs(SVGFile,"</tspan>");
         pend = -shift;
         continue;
      }

      /* Ordinary text, up to the next control code                       */
      j = 0;
      while(i < n && j < SVG_MAXTEXT &&
            !((text[i] == '\\' || text[i] == '^' || text[i] == '_') &&
              i+1 < n))
         buffer[j++] = text[i++];
      i--;
      buffer[j] = '\0';
      if(pend != 0.0)
      {
         sprintf(SVG_pbuf,"<tspan dy=\"%.3f\">",pend);
         myputs(SVGFile,SVG_pbuf);
         PutEscaped(buffer);
         myputs(SVGFile,"</tspan>");
         pend = 0.0;
      }
      else
         PutEscaped(buffer);
   }
}

/* A <text> in the current font and pen colour, its baseline at x,y (SVG
   units); anchor 0: start, 1: middle, 2: end; turned by rotate degrees
   (anticlockwise) about x,y                                               */
static void WriteText(double x, double y, int anchor, double rotate,
                      char *label)
{
   char col[10];

   SVGStroke();
   ColourStr(col, SVGRGB);
   if(rotate != 0.0)
      sprintf(SVG_pbuf,"<text transform=\"translate(%.3f %.3f) rotate(%.1f)\" x=\"0\" y=\"0\"",
              x, y, -rotate);
   else
      sprintf(SVG_pbuf,"<text x=\"%.3f\" y=\"%.3f\"",x,y);
   myputs(SVGFile,SVG_pbuf);
   myputs(SVGFile," font-family=\"");
   myputs(SVGFile,SVGFamily);
   sprintf(SVG_pbuf,"\" font-size=\"%.3f\"",SVGTextHeight);
   myputs(SVGFile,SVG_pbuf);
   if(strcmp(SVGWeight,"normal"))
   {
      sprintf(SVG_pbuf," font-weight=\"%s\"",SVGWeight);
      myputs(SVGFile,SVG_pbuf);
   }
   if(strcmp(SVGStyle,"normal"))
   {
      sprintf(SVG_pbuf," font-style=\"%s\"",SVGStyle);
      myputs(SVGFile,SVG_pbuf);
   }
   if(anchor == 1)      myputs(SVGFile," text-anchor=\"middle\"");
   else if(anchor == 2) myputs(SVGFile," text-anchor=\"end\"");
   sprintf(SVG_pbuf," fill=\"%s\" xml:space=\"preserve\">",col);
   myputs(SVGFile,SVG_pbuf);
   PutText(label);
   myputs(SVGFile,"</text>\n");
}

/***************************************************************************/
/*>int SVGLText(double X, double Y, char *label)
   ---------------------------------------------
   Left justified text, its baseline at Y (as PSLText())
   11.12.26 Original
*/
int SVGLText(double X,
             double Y,
             char   *label)
{
   double x = SVGX(X), y = SVGY(Y);

   WriteText(x, y, 0, 0.0, label);
   TextLimits(x, y, EstWidth(label,SVGTextHeight), SVGTextHeight, 0);
   return(0);
}

/***************************************************************************/
/*>int SVGLCText(double X, double Y, char *label)
   ----------------------------------------------
   Left justified text, centred on Y (as PSLCText())
   11.12.26 Original
*/
int SVGLCText(double X,
              double Y,
              char   *label)
{
   double x = SVGX(X),
          y = SVGY(Y) + SVGTextHeight / 2.0 - 2.0;

   WriteText(x, y, 0, 0.0, label);
   TextLimits(x, y, EstWidth(label,SVGTextHeight), SVGTextHeight, 0);
   return(0);
}

/***************************************************************************/
/*>int SVGROffText(double X, double Y, double offset, char *label)
   ---------------------------------------------------------------
   Right justified text, centred on Y, offset along x by offset points
   (as PSROffText(): y-axis labels)
   11.12.26 Original
*/
int SVGROffText(double X,
                double Y,
                double offset,
                char   *label)
{
   double x = SVGX(X) - 4.0 + offset,
          y = SVGY(Y) + SVGTextHeight / 2.0 - 2.0;

   WriteText(x, y, 2, 0.0, label);
   TextLimits(x, y, EstWidth(label,SVGTextHeight), SVGTextHeight, 2);
   return(0);
}

/***************************************************************************/
/*>int SVGCTText(double X, double Y, double Offset, char *label)
   -------------------------------------------------------------
   Centred text with X,Y its top centre, lowered by -Offset points (as
   PSCTText(): x-axis labels and title)
   11.12.26 Original
*/
int SVGCTText(double X,
              double Y,
              double Offset,
              char   *label)
{
   double x, y;

   while(*label == ' ') label++;
   x = SVGX(X);
   y = SVGY(Y) + SVGTextHeight - Offset;
   WriteText(x, y, 1, 0.0, label);
   TextLimits(x, y, EstWidth(label,SVGTextHeight), SVGTextHeight, 1);
   return(0);
}

/***************************************************************************/
/*>int SVGCBText(double X, double Y, double Offset, char *label)
   -------------------------------------------------------------
   Centred text with X,Y its bottom centre, lowered by Offset times the
   text height (as PSCBText())
   11.12.26 Original
*/
int SVGCBText(double X,
              double Y,
              double Offset,
              char   *label)
{
   double x, y;

   while(*label == ' ') label++;
   x = SVGX(X);
   y = SVGY(Y) + 2.0 + SVGTextHeight * Offset;
   WriteText(x, y, 1, 0.0, label);
   TextLimits(x, y, EstWidth(label,SVGTextHeight), SVGTextHeight, 1);
   return(0);
}

/***************************************************************************/
/*>int SVGVText(double x, double y, double xoff, char *text, char *font,
                double size, char *label, char *lfont, double lsize)
   ---------------------------------------------------------------------
   Text reading up the page, centred on y, to the left of x by the width
   of label (in lfont at lsize), 5 points and -xoff points (as PSVText():
   the y-axis title). Leaves the font as font at size.
   11.12.26 Original
*/
int SVGVText(double x,
             double y,
             double xoff,
             char   *text,
             char   *font,
             double size,
             char   *label,
             char   *lfont,
             double lsize)
{
   double sx, sy, width;

   sx = SVGX(x) - EstWidth(label, lsize) - 5.0 + xoff;
   sy = SVGY(y);

   SVGFont(font, size);
   WriteText(sx, sy, 1, 90.0, text);

   width = EstWidth(text, size);
   Limits(sx - size,       sy - width / 2.0);
   Limits(sx + size * 0.3, sy + width / 2.0);
   return(0);
}

/***************************************************************************/
/*>int SVGMark(double X, double Y, int mark, double dpsize)
   --------------------------------------------------------
   A data point mark, as PSMark(): open marks drawn in the pen's line,
   filled ones in its colour
   11.12.26 Original
*/
int SVGMark(double X,
            double Y,
            int    mark,
            double dpsize)
{
   double x = SVGX(X),
          y = SVGY(Y),
          s = dpsize / 4.0;   /* Half the mark's width (as PSMark())       */
   int    filled = 0;

   if(mark <= 0 || mark > 12) return(0);
   SVGStroke();

   switch(mark)
   {
   case 1:                             /* Cross                            */
      sprintf(SVG_pbuf,"<path d=\"M%.3f %.3f L%.3f %.3f M%.3f %.3f L%.3f %.3f\"",
              x-s, y+s, x+s, y-s, x+s, y+s, x-s, y-s);
      break;
   case 3:                             /* Filled square                    */
      filled = 1;
   case 2:                             /* Open square                      */
      sprintf(SVG_pbuf,"<rect x=\"%.3f\" y=\"%.3f\" width=\"%.3f\" height=\"%.3f\"",
              x-s, y-s, 2.0*s, 2.0*s);
      break;
   case 5:                             /* Filled circle                    */
      filled = 1;
   case 4:                             /* Open circle                      */
      sprintf(SVG_pbuf,"<circle cx=\"%.3f\" cy=\"%.3f\" r=\"%.3f\"",x,y,s);
      break;
   case 7:                             /* Filled diamond                   */
      filled = 1;
   case 6:                             /* Open diamond                     */
      sprintf(SVG_pbuf,"<path d=\"M%.3f %.3f L%.3f %.3f L%.3f %.3f L%.3f %.3f Z\"",
              x-s, y, x, y-s, x+s, y, x, y+s);
      break;
   case 9:                             /* Filled triangle                  */
      filled = 1;
   case 8:                             /* Open triangle                    */
      sprintf(SVG_pbuf,"<path d=\"M%.3f %.3f L%.3f %.3f L%.3f %.3f Z\"",
              x-s, y+s, x, y-s, x+s, y+s);
      break;
   case 11:                            /* Filled inverted triangle         */
      filled = 1;
   case 10:                            /* Open inverted triangle           */
      sprintf(SVG_pbuf,"<path d=\"M%.3f %.3f L%.3f %.3f L%.3f %.3f Z\"",
              x-s, y-s, x, y+s, x+s, y-s);
      break;
   case 12:                            /* Plus sign                        */
      sprintf(SVG_pbuf,"<path d=\"M%.3f %.3f L%.3f %.3f M%.3f %.3f L%.3f %.3f\"",
              x-s, y, x+s, y, x, y-s, x, y+s);
      break;
   }
   myputs(SVGFile,SVG_pbuf);
   if(filled) FillColour(SVGRGB);
   else       StrokeAttrs();
   myputs(SVGFile,"/>\n");

   Limits(x-s, y-s);
   Limits(x+s, y+s);
   return(0);
}

/***************************************************************************/
/* A hatch pattern (1-6, as PSHatchBox()) in the pen colour, in <defs>;
   returns its number (its id is hatch<n>)                                 */
static int HatchDef(int pattern)
{
   double s  = SVGHatchSpace,
          d  = SVGHatchSpace / sqrt(2.0),   /* Spacing across diagonals    */
          t;
   char   col[10],
          path[160];
   int    id = ++SVGNextId;

   ColourStr(col, SVGRGB);
   switch(pattern)
   {
   case 1:                    /* Up slanting: lines rotated               */
   case 2:                    /* Down slanting                            */
      t = d;
      sprintf(path,"M0 %.3f L%.3f %.3f",t/2.0,t,t/2.0);
      break;
   case 3:                    /* Horizontal                               */
      t = s;
      sprintf(path,"M0 %.3f L%.3f %.3f",t/2.0,t,t/2.0);
      break;
   case 4:                    /* Vertical                                 */
      t = s;
      sprintf(path,"M%.3f 0 L%.3f %.3f",t/2.0,t/2.0,t);
      break;
   case 5:                    /* Both slants: a grid rotated              */
      t = d;
      sprintf(path,"M0 %.3f L%.3f %.3f M%.3f 0 L%.3f %.3f",
              t/2.0,t,t/2.0,t/2.0,t/2.0,t);
      break;
   default:                   /* 6: Horizontal and vertical               */
      t = s;
      sprintf(path,"M0 %.3f L%.3f %.3f M%.3f 0 L%.3f %.3f",
              t/2.0,t,t/2.0,t/2.0,t/2.0,t);
      break;
   }

   sprintf(SVG_pbuf,"<defs><pattern id=\"hatch%d\" patternUnits=\"userSpaceOnUse\" \
width=\"%.3f\" height=\"%.3f\"",id,t,t);
   myputs(SVGFile,SVG_pbuf);
   if(pattern == 1)
      myputs(SVGFile," patternTransform=\"rotate(-45)\"");
   else if(pattern == 2 || pattern == 5)
      myputs(SVGFile," patternTransform=\"rotate(45)\"");
   sprintf(SVG_pbuf,"><path d=\"%s\" fill=\"none\" stroke=\"%s\" \
stroke-width=\"%.3f\"/></pattern></defs>\n",path,col,SVGHatchThick);
   myputs(SVGFile,SVG_pbuf);

   return(id);
}

/* The shade of grey of a fill pattern (1-6, as AMSetPattern() for PS)    */
static unsigned long GreyOf(int pattern)
{
   static double grey[7] = {0.0, 0.833, 0.667, 0.500, 0.333, 0.167, 0.0};
   unsigned long g;

   if(pattern < 0 || pattern > 6) pattern = 0;
   g = (unsigned long)(grey[pattern] * 255.0 + 0.5);
   return((g << 16) | (g << 8) | g);
}

/***************************************************************************/
/*>int SVGFillRect(double x1, double y1, double x2, double y2, int pattern,
                   int hatching)
   ------------------------------------------------------------------------
   Fills a rectangle (a bar): white for pattern 0, else hatched or a
   shade of grey, as AMRect() does for PostScript. The outline is drawn
   separately.
   11.12.26 Original
*/
int SVGFillRect(double x1,
                double y1,
                double x2,
                double y2,
                int    pattern,
                int    hatching)
{
   double xa = SVGX(x1), ya = SVGY(y1),
          xb = SVGX(x2), yb = SVGY(y2),
          t;
   int    id = 0;

   SVGStroke();
   if(xa > xb) { t = xa; xa = xb; xb = t; }
   if(ya > yb) { t = ya; ya = yb; yb = t; }

   sprintf(SVG_pbuf,"<rect x=\"%.3f\" y=\"%.3f\" width=\"%.3f\" height=\"%.3f\"",
           xa, ya, xb-xa, yb-ya);

   if(pattern && hatching)
   {
      /* A white box, then the hatching over it                           */
      myputs(SVGFile,SVG_pbuf);
      FillColour(0xFFFFFFUL);
      myputs(SVGFile,"/>\n");
      id = HatchDef(pattern);
      sprintf(SVG_pbuf,"<rect x=\"%.3f\" y=\"%.3f\" width=\"%.3f\" height=\"%.3f\"",
              xa, ya, xb-xa, yb-ya);
      myputs(SVGFile,SVG_pbuf);
      sprintf(SVG_pbuf," fill=\"url(#hatch%d)\" stroke=\"none\"/>\n",id);
      myputs(SVGFile,SVG_pbuf);
   }
   else
   {
      myputs(SVGFile,SVG_pbuf);
      FillColour(pattern ? GreyOf(pattern) : 0xFFFFFFUL);
      myputs(SVGFile,"/>\n");
   }

   Limits(xa, ya);
   Limits(xb, yb);
   return(0);
}

/* The path of a pie slice: centre xc,yc and radius rad (SVG units), from
   start to end degrees anticlockwise, closed at the centre               */
static void WedgePath(double xc, double yc, double rad, double start,
                      double end)
{
   double sweep = end - start,
          x1, y1, x2, y2, xm, ym;

   while(sweep < 0.0)    sweep += 360.0;
   while(sweep > 360.0)  sweep -= 360.0;

   x1 = xc + rad * cos(PI*start/180.0);
   y1 = yc - rad * sin(PI*start/180.0);
   x2 = xc + rad * cos(PI*end/180.0);
   y2 = yc - rad * sin(PI*end/180.0);

   if(sweep >= 359.999)
   {
      /* The whole circle: two halves                                     */
      xm = xc - rad * cos(PI*start/180.0);
      ym = yc + rad * sin(PI*start/180.0);
      sprintf(SVG_pbuf,"M%.3f %.3f A%.3f %.3f 0 1 0 %.3f %.3f \
A%.3f %.3f 0 1 0 %.3f %.3f Z",
              x1, y1, rad, rad, xm, ym, rad, rad, x1, y1);
   }
   else
   {
      sprintf(SVG_pbuf,"M%.3f %.3f L%.3f %.3f A%.3f %.3f 0 %d 0 %.3f %.3f Z",
              xc, yc, x1, y1, rad, rad, (sweep > 180.0 ? 1 : 0), x2, y2);
   }
   myputs(SVGFile,SVG_pbuf);
}

/***************************************************************************/
/*>int SVGWedge(double xc, double yc, double rad, double start, double end,
                int pattern, int hatching)
   ------------------------------------------------------------------------
   A pie slice: centre xc,yc, radius rad (a fraction of the plot's width)
   from start to end degrees anticlockwise. Filled if pattern is not 0
   (hatched or grey, as AMWedge() for PostScript), then outlined in the
   pen's line.
   11.12.26 Original
*/
int SVGWedge(double xc,
             double yc,
             double rad,
             double start,
             double end,
             int    pattern,
             int    hatching)
{
   double x = SVGX(xc),
          y = SVGY(yc),
          r = rad * SVGxpic * 72.0;
   int    id;

   SVGStroke();
   if(pattern)
   {
      if(hatching)
      {
         id = HatchDef(pattern);
         myputs(SVGFile,"<path d=\"");
         WedgePath(x, y, r, start, end);
         sprintf(SVG_pbuf,"\" fill=\"url(#hatch%d)\" stroke=\"none\"/>\n",id);
         myputs(SVGFile,SVG_pbuf);
      }
      else
      {
         myputs(SVGFile,"<path d=\"");
         WedgePath(x, y, r, start, end);
         myputs(SVGFile,"\"");
         FillColour(GreyOf(pattern));
         myputs(SVGFile,"/>\n");
      }
   }

   myputs(SVGFile,"<path d=\"");
   WedgePath(x, y, r, start, end);
   myputs(SVGFile,"\"");
   StrokeAttrs();
   myputs(SVGFile,"/>\n");

   Limits(x - r, y - r);
   Limits(x + r, y + r);
   return(0);
}
