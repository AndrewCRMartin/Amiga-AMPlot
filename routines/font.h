/***************************************************************************

   Program:    
   File:       font.h
   
   Version:    V1.0
   Date:       06.02.91
   Function:   Include file for font.c
   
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
   Inlcude file for font.c which defines SetUpFont

****************************************************************************

   Usage:
   ======
   Is included by font.c and should be included by all routines calling
   SetUpFont()

****************************************************************************

   Revision History:
   =================
   11.12.26 Return types given in the prototypes (int where there was none)

***************************************************************************/
#ifndef _FONT_H
#define _FONT_H

typedef struct FontEntry
{
   char name[81];
   char PSname[81];
   int  size;
   struct TextFont *font;
   struct FontEntry *next,
                    *prev;
} LOADEDFONT;

/************************************************************************/
#ifdef FONT_MAIN
LOADEDFONT *fontlist = NULL;
#else
extern LOADEDFONT *fontlist;
#endif

/************************************************************************/
/* Prototypes
*/
int SetUpFont(struct RastPort *RPort, char *fontname, int size);
struct TextFont *infontlist(LOADEDFONT *fontlist, char *name, int size);
char *CorrectPSCase(char *font);


#endif
