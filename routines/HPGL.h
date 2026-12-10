/***************************************************************************

   Program:    
   File:       HPGL.h
   
   Version:    V1.0
   Date:       25.03.91
   Function:   Include file for HPGL support
   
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

***************************************************************************/
int HPGLInit(void);
int HPGLPen(int num);
int HPGLMove(double x,
             double y);
int HPGLDraw(double x,
             double y);
int HPGLLText(double x,
              double y,
              char *string);
int HPGLFont(int font,
             int size);
int HPGLCross(double x, 
              double y, 
              double size);
/**************************************************************************/
#ifdef HPGL_MAIN
struct FileHandle *HPGLFile;

/**************************************************************************/
#else
extern struct FileHandle *HPGLFile;

#endif
