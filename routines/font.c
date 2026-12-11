/***************************************************************************

   Program:    
   File:       SetUpFont.c
   
   Version:    V1.0
   Date:       06.02.91
   Function:   Maintain a list of loaded fonts
   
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
   This routine should be called rather than OpenDiskFont() to load a font
   from disk. It maintains a list of fonts which have already been loaded
   thus avoiding disk access for fonts which we've already got in memory.
   The routine also builds the equivalent PostScript font name should it
   be required.
   If you give the routine a fontname without the .font suffix, it will
   be added. Similarly, if you specify any PostScript type suffixes
   (e.g. -Roman, -Italic, -Oblique, -Bold, etc.) these will be removed from
   the name before setting the Amiga font name, but will be kept for the
   PostScript name. Additionally, if you specify the name Times, the suffix
   -Roman will be added for PostScript.

   If you compile with SETSIZE defined, the Amiga font sizes will be limited
   to one of the sizes specified in the amsize[] array.
   
   Compile with DEMO defined for a demonstration.
   
****************************************************************************

   Usage:
   ======
   SetUpFont(RPort,fontname,size)
   Input:   struct RastPort   *RPort      Pointer to rastport
            char              *fontname   Name of the font
            int               size        Size of font

   Calls StringToLower() and KillLeadSpaces() from general.c

****************************************************************************

   Revision History:
   =================
   10.12.26 Includes "mylib:general.h" rather than "general.h", like the
            other library routines (the same file on the Amiga).
   11.12.26 Function definitions in ANSI style: return types given (int
            where there was none), parameters declared in the list

***************************************************************************/


#define  MAXLABEL 80
#define  FONT_MAIN 1

#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <ctype.h>

#include <exec/types.h>
#include <intuition/intuition.h>

#include <proto/all.h>

#include "macros.h"
#include "font.h"
#include "mylib:general.h"

/*------------------------------------------------------------------------*/
/* Prototypes
*/
char *CorrectPSCase(char *fontname);

/*------------------------------------------------------------------------*/
int SetUpFont(struct RastPort *RPort, char *fontname, int size)
{
   char  *font,
         *amifont;
   int    i;

#ifdef SETSIZE
   int    j,diff,mindiff=999;
   int    amsize[] = {11,13,15,18,24};
#endif
   static int nfonts=0;

   struct TextFont *FontPtr;
   static struct TextAttr ThisFont;
   
   LOADEDFONT *p;
   
   font    = (char *)malloc(MAXLABEL * sizeof(char));
   amifont = (char *)malloc(MAXLABEL * sizeof(char));
   
#ifdef SETSIZE
   /* Get the nearest available Amiga font size */
   for(i=0;i<5;i++)
   {
      diff = abs((size-amsize[i]));
      if(diff<mindiff)
      {
         mindiff = diff;
         j=i;
      }
   }
#ifdef DEBUG
   printf("Requested font size %d, Amiga size %d\n", size,amsize[j]);
#endif
   size = amsize[j];
#endif /* SETSIZE */


   StringToLower(fontname,font);
   font = KillLeadSpaces(font);
   
   /* End the string if there is a space, a . or a - */
   for(i=0;i<MAXLABEL;i++)
   {
      if(font[i] == ' ' || font[i] == '.' || font[i] == '-')
      {
         font[i]='\0';
         break;
      }
   }
   
   amifont = strcat(font,".font");
   
   if(nfonts)   /* If we've got any fonts in our fontlist */
   {
      /* Check the list */
      if((FontPtr = (struct TextFont *)infontlist(fontlist,amifont,size))==NULL)
      {
         /* We haven't got this font */
         
         ThisFont.ta_Name  = amifont;
         ThisFont.ta_YSize = size;
         ThisFont.ta_Style = 0;
         ThisFont.ta_Flags = 0;

         FontPtr = (struct TextFont *)OpenDiskFont(&ThisFont);
         if(FontPtr == 0)
         {
            printf("Unable to open %s at %d points high\n",fontname,size);
      
            free(font);
            free(amifont);
            return(0);
         }

         /* Add this font to our list */
         for(p=fontlist;p->next;NEXT(p));
         ALLOCNEXTPREV(p,LOADEDFONT);
         p->next  = NULL;
         strcpy(p->name,amifont);
         strcpy(p->PSname,CorrectPSCase(fontname));
         if((p->PSname[5] != '-')&&(!strncmp(p->PSname,"Times",5)))
            strncpy((p->PSname)+5,"-Roman\0",7);
         p->size = size;
         p->font = FontPtr;
         nfonts++;
      }
   }
   else  /* We haven't got _any_ fonts in the list */
   {
      
      ThisFont.ta_Name  = amifont;
      ThisFont.ta_YSize = size;
      ThisFont.ta_Style = 0;
      ThisFont.ta_Flags = 0;

      FontPtr = (struct TextFont *)OpenDiskFont(&ThisFont);
      if(FontPtr == 0)
      {
         printf("Unable to open %s at %d points high\n",fontname,size);
   
         free(font);
         free(amifont);
         return(0);
      }
      /* Add this font to our list */
      INIT(fontlist,LOADEDFONT);
      fontlist->prev  = NULL;
      fontlist->next  = NULL;
      strcpy(fontlist->name,amifont);
      strcpy(fontlist->PSname,CorrectPSCase(fontname));
      if((fontlist->PSname[5] != '-')&&(!strncmp(fontlist->PSname,"Times",5)))
         strncpy((fontlist->PSname)+5,"-Roman\0",7);
      fontlist->size = size;
      fontlist->font = FontPtr;
      nfonts++;
   }
      
   /* Now we can actually set up the font */
#ifndef DEMO   /* Don't bother if this is the demo */
   SetFont(RPort,FontPtr);
#endif
   free(font);
   free(amifont);
   return(0);
}

/*------------------------------------------------------------------------*/
struct TextFont *infontlist(LOADEDFONT *fontlist, char *name, int size)
{
   LOADEDFONT *p;
   
   for(p=fontlist;p;NEXT(p))
   {
      if(!strcmp(p->name,name) && p->size == size)
         return(p->font);
   }
   return(0);
}


/*------------------------------------------------------------------------*/
char *CorrectPSCase(char *font)
{
   /* Goes through a fontname and fixes case to match the required standard
      for PostScript */
   int i;
   /* Set the first character to UC */
   font[0] = toupper(font[0]);
   /* Set everything else to lower */
   for(i=1;i<strlen(font);i++)
      font[i] = tolower(font[i]);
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


/***************************************************************************
*                                                                          *
*                    DEMO CODE --- #define DEMO to compile                 *
*                                                                          *
***************************************************************************/
#ifdef DEMO

struct DiskfontBase *DiskfontBase;
int main(void)
{
   char name[80];
   int  size,j;
   LOADEDFONT *p;

   if((DiskfontBase = (struct DiskfontBase *)
       OpenLibrary("diskfont.library",0))==NULL)
   {
      printf("Can't open diskfont library\n");
   }
   else
   {
      for(j=0;j<5;j++)
      {
         printf("Enter font name: ");
         scanf("%s",name);
         printf("Enter font size: ");
         scanf("%d",&size);
         
         /* For real code NULL would be the RastPort */
         SetUpFont(NULL,name,size); 
      }
      for(p=fontlist;p;NEXT(p))
         printf("%20s %20s %5d\n",p->name,p->PSname,p->size);
   }
   
   exit(0);
}
#endif

