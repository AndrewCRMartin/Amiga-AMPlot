/***************************************************************************

   Program:    
   File:       General.c
   
   Version:    V1.5
   Date:       06.02.91
   Function:   Generally useful routines
   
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
   These are generally useful C routines, mostly string handling.

****************************************************************************

   Usage:
   ======
   StringToLower(string1,string2)
   Input:      char  *string1       A character string
   Output:     char  *string2       A second string

   This routine converts an upper or mixed case string to lower case


   StringToUpper(string1,string2)
   Input:      char  *string1       A character string
   Output:     char  *string2       A second string
   
   This routine converts a lower or mixed case string to upper case
   
   
   
   char *KillLeadSpaces(string)
   Input:      char  *string        A character string
   Returns:   *char                 A pointer to the string with the leading
                                    spaces removed
   This routine strips leading spaces from a string.


   KillLine(fp)
   Input:      FILE  *fp            A file pointer
   
   This routine reads characters from a file till it reaches a '\n' or 
   the end of file.


   setextn(file,extn)
   Input:      char  *extn          The extension to be forced
   I/O:        char  *file          The filename to be modified

   This routine modifies a string to force a particular extension


   index(string,ch)
   Input:      char  *string        A string
                     ch             A character for which to search
   Returns:    int                  The offset of ch in string.
   
   Returns the offset of a character in a string. -1 if not found.
   
   
   Word(string1,string2)
   Input:      char  *string1       A string
   Output:     char  *string2       A new string
   
   Removes leading spaces and extracts a space/tab delimited word.

   WordN(string1,string2)
   Input:      char  *string1       A string
               int   MaxChar        Max characters to copy
   Output:     char  *string2       A new string

   Removes leading spaces and extracts a space/tab delimited word. A maximum
   of MaxChar characters will be copied into the word. If necessary a 
   terminating NULL will be added *after* MaxChar other characters. Thus
   MaxChar should always be at least 1 smaller than the size of string2.

****************************************************************************

   Revision History:
   =================
   V1.1  08.02.91    Added KillLine()
   V1.2  10.02.91    Added setextn() and index()
   V1.3  20.03.91    Added Word()
   V1.4  28.05.92    ANSIed
   V1.5  22.06.92    Added tab check to Word(). Improved setextn().
                     Added WordN(). Documented other routines.
   11.12.26 Function definitions in ANSI style: return types given (int
            where there was none), parameters declared in the list
***************************************************************************/
#include <string.h>
#include <ctype.h>
#include <stdio.h>

#ifndef TRUE
#define TRUE   1
#define FALSE  0
#endif

#include "mylib:general.h"

/***************************************************************************/
/*>StringToLower(char *string1, char *string2)
   -------------------------------------------
   Input:      char  *string1       A character string
   Output:     char  *string2       A second string
   
   This routine converts a lower or mixed case string to lower case.
   
   06.02.91 Original
   28.05.92 ANSIed
*/
int StringToLower(char *string1,
                  char *string2)
{
   int i;
   
   for(i=0;i<strlen(string1);i++)
      string2[i]=tolower(string1[i]);
   string2[i]='\0';
      
   return(0);
}

/***************************************************************************/
/*>StringToUpper(char *string1, char *string2)
   -------------------------------------------
   Input:      char  *string1       A character string
   Output:     char  *string2       A second string
   
   This routine converts a lower or mixed case string to upper case.
   
   06.02.91 Original
   28.05.92 ANSIed
*/
int StringToUpper(char *string1,
                  char *string2)
{
   int i;
   
   for(i=0;i<strlen(string1);i++)
      string2[i]=toupper(string1[i]);
   string2[i]='\0';
      
   return(0);
}

/***************************************************************************/
/*>char *KillLeadSpaces(char *string)
   ----------------------------------
   Input:      char  *string        A character string
   Returns:   *char                 A pointer to the string with the leading
                                    spaces removed

   This routine strips leading spaces from a string.
   
   06.02.91 Original
   28.05.92 ANSIed
*/
char *KillLeadSpaces(char *string)
{
   while (*string == ' ') string ++;
   return(string);
}

/***************************************************************************/
/*>KillLine(FILE *fp)
   ------------------
   Input:      FILE  *fp            A file pointer
   
   This routine reads characters from a file till it reaches a '\n' or 
   the end of file.

   08.02.91 Original
   28.05.92 ANSIed
*/
int KillLine(FILE *fp)
{
   int ch;
   
   ch = getc(fp);
   while(ch!='\n' && !feof(fp)) ch=getc(fp);
   
   return(0);
}
/***************************************************************************/
/*>setextn(char *File, char *Ext)
   -------------------------------
   Force a filename extension. Modifies the input filename to have the
   specified extension. Note that the string File should be large enough
   to cope with longer extensions, if required.
   10.02.91 Original
   28.05.92 ANSIed
   22.06.92 Improved to work from end of string for Unix filenames, etc.
*/
int setextn(char *File, char *Ext)
{
   int   pos,
         InDir    = FALSE;
   
   pos = strlen(File);
   
   while(--pos >= 0 && File[pos] != '.')
   {
      if(File[pos] == ':' || File[pos] == '/')
      {
         InDir = TRUE;
         break;
      }
   }
   
   if(pos >= 0 && !InDir)           /* Dot found, change extension         */
   {
      strcpy(File+pos+1, Ext);
      File[pos+1+strlen(Ext)] = '\0';
   }
   else                             /* No dot found, just append ext.      */
   {
      strcat(File,".");
      strcat(File,Ext);
   }
   
   return(0);
}
/***************************************************************************/
/*>index(char *string, char ch)
   ----------------------------
   Input:      char  *string        A string
                     ch             A character for which to search
   Returns:    int                  The offset of ch in string.
   
   Returns the offset of a character in a string. -1 if not found. This is
   used in a similar manner to strchr(), but gives an offset in the string
   rather than a pointer to the character.

   10.02.91 Original
   28.05.92 ANSIed
*/
int index(char  *string,
          char  ch)
{
   int count;
   
   for(count=0;count<strlen(string);count++)
      if(string[count] == ch) break;
      
   if(count >= strlen(string)) count = -1;
   
   return(count);
}
/***************************************************************************/
/*>Word(char *string1, char *string2)
   ----------------------------------
   Input:      char  *string1       A string
   Output:     char  *string2       A new string
   Removes leading spaces and extracts a space/tab delimited word. string2
   must have the same amount of space as string1.

   20.03.91 Original
   28.05.92 ANSIed
   22.06.92 Added tab check.
*/
int Word(char  *string1,
         char  *string2)
{
   int j;
   char *str;
   
   str = KillLeadSpaces(string1);
   strcpy(string2,str);
   
   for(j=0;j<strlen(string2);j++)
   {
      if(string2[j] == ' ' || string2[j] == '\t')
      {
         string2[j] = '\0';
         break;
      }
   }
   
   return(0);
}

/***************************************************************************/
/*>WordN(char *string1, char *string2, int MaxChar)
   ------------------------------------------------
   Input:      char  *string1       A string
               int   MaxChar        Max characters to copy
   Output:     char  *string2       A new string
   Removes leading spaces and extracts a space/tab delimited word. A maximum
   of MaxChar characters will be copied into the word. If necessary a 
   terminating NULL will be added *after* MaxChar other characters. Thus
   MaxChar should always be at least 1 smaller than the size of string2.

   22.06.92 Original based on Word()
*/
int WordN(char  *string1,
          char  *string2,
          int   MaxChar)
{
   int j;
   char *str;
   
   str = KillLeadSpaces(string1);
   strncpy(string2,str,MaxChar);
   string2[MaxChar] = '\0';
   
   for(j=0; j<strlen(string2); j++)
   {
      if(string2[j] == ' ' || string2[j] == '\t')
      {
         string2[j] = '\0';
         break;
      }
   }
   
   return(0);
}

