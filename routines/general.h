/***************************************************************************

   Program:    
   File:       General.h
   
   Version:    V1.1
   Date:       06.02.91
   Function:   Defines for general.c
   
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

****************************************************************************

   Usage:
   ======

****************************************************************************

   Revision History:
   =================
   V1.1     08.12.92
   Changed KillLine() to use FILE parameter; only used if _STDIO_H defined.

***************************************************************************/
int StringToLower(char *string1,
                  char *string2);
int StringToUpper(char *string1,
                  char *string2);
char *KillLeadSpaces(char *string);

#ifdef _STDIO_H
int KillLine(FILE *fp);
#endif

int setextn(char *File,
            char *Ext);
int index(char *string,
          char ch);
int Word(char *string1,
         char *string2);
int WordN(char *string1,
          char *string2,
          int MaxChar);
