/***************************************************************************

   Program:    
   File:       pad.c
   
   Version:    V1.1
   Date:       09.09.91
   Function:   
   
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
   
   pad(string,length)
   ------------------
   Pads a string to length with spaces
   
   padterm(string,length)
   ----------------------
   Pads a string to length with spaces and puts a null in the next position.
   
****************************************************************************

   Usage:
   ======
   
   pad(string,length)
   I/O:     char     *string     String to be padded
   Input:   int      length      Length to which to pad
   
   padterm(string,length)
   I/O:     char     *string     String to be padded
   Input:   int      length      Length to which to pad

****************************************************************************

   Revision History:
   =================
   V1.1  08.12.92
   Includes string.h
   11.12.26 Function definitions in ANSI style: return types given (int
            where there was none), parameters declared in the list
   
***************************************************************************/
#include <string.h>

int pad(char *string,
        int  length)
{
   int i;
   
   for(i=strlen(string); i<length; i++)
      string[i] = ' ';

   return(0);
}

int padterm(char *string,
            int  length)
{
   int i;
   
   for(i=strlen(string); i<length; i++)
      string[i] = ' ';
   string[length] = '\0';

   return(0);
}
