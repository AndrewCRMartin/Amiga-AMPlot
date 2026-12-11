/****************************************************************************

   Program:    AMPlot2
   File:       Fonts.c
   
   Version:    V1.0
   Date:       01.04.92
   Function:   Font handling functions
   
   Copyright:  SciTech Software 1992
   Author:     Dr. Andrew C. R. Martin
   Address:    SciTech Software
               23, Stag Leys,
               Ashtead,
               Surrey,
               KT21 2TD.
   Phone:      +44 (0372) 275775
   EMail:      UUCP: cbmuk!cbmuka!scitec!amartin
               JANET: andrew@uk.ac.ox.biop
               
*****************************************************************************

   This program is copyright. Any copying without the permission of
   SciTech Software is illegal.

*****************************************************************************

   Description:
   ============

*****************************************************************************

   Usage:
   ======

*****************************************************************************

   Revision History:
   =================
   10.12.26 PS2AmigaFont(): memmove(), not strcpy(), to drop leading
            spaces, as the source and destination overlap (twice).
            SetAmigaFont(): no longer copies names over the first one.
   11.12.26 Function definitions in ANSI style: return types given (int
            where there was none), parameters declared in the list

****************************************************************************/
#define FONTS_MAIN 1

#include "includes.h"
#include <libraries/diskfont.h>
#include <intuition/intuitionbase.h>
#include "mylib:general.h"    /* StringToLower() (10.12.26)                */

/***************************************************************************/
/* Local structure definitions
*/

/* LOADEDFONT is used to store info on fonts we've already loaded          */
typedef struct FontEntry
{
   struct FontEntry        *next,
                           *prev;
   struct TextFont         *font;
   int                     Size,
                           ReqSize;
   char                    name[MAXBUFF];
} LOADEDFONT;

/* AVAILFONT is used to store available sizes for each font                */
typedef struct FontAvailSizes
{
   struct FontAvailSizes   *next,
                           *prev;
   int                     *sizes,
                           nsizes;
   char                    name[MAXBUFF];
}  AVAILFONT;

/***************************************************************************/
/* Local external definitions.
*/
static LOADEDFONT    *fontlist       = NULL;    /* The loaded font list    */
static AVAILFONT     *AvailableFonts = NULL;    /* The avail sizes list    */

/***************************************************************************/
/*>CorrectPSCase(STATICTEXT *stext)
   --------------------------------
   Takes a PostScript font name, appends -Roman if it just says Times and 
   corrects the case to match the standard.
   01.04.92 Framework
   05.05.92 Added actual call commented out
   07.05.92 Removed comment...
*/
int CorrectPSCase(STATICTEXT *stext)
{
   if((stext->PSFont[5] != '-')&&(!strncmp(stext->PSFont,"Times",5)))
         strncpy((stext->PSFont)+5,"-Roman\0",7);
   correctcase(stext->PSFont);

   return(0);
}

/***************************************************************************/
/*>PS2AmigaFont(STATICTEXT *stext)
   -------------------------------
   Takes the PostScript font name and size and works out the best Amiga
   version.
   01.04.92 Framework
   05.05.92 Original
   06.05.92 Added reading of font translation table
   29.06.92 Added HPGL translations
   10.12.26 Linux: the default translation keeps the style after a '-'
            ("times-bold"): the screen fonts know the PostScript fonts'
            names, so the screen shows the style chosen
*/
extern char *KillLeadSpaces(char *text);

int PS2AmigaFont(STATICTEXT *stext)
{
   int               i,                   /* Counter                       */
                     done,                /* Flag for having translated    */
                     nvalues,             /* Number of values read         */
                     HPGLFont;            /* HPGL font number              */
   char              *ptr,                /* To use with KillLeadSpaces    */
                     buffer[MAXBUFF];     /* Buffer for reading file       */
   static int        firstcall   = TRUE,  /* Only read table on first call */
                     ntrans      = 0;     /* Number of translations        */
   struct FileHandle *fh         = NULL;  /* Translation table file        */
   IOBUFF            iobuff;              /* Buffered i/o                  */
   
   if(firstcall)
   {
      firstcall = FALSE;
      
      /* Clear all the pointers, so we can free safely on cleanup */
      for(i=0; i<MAXTRANS; i++)
      {
         FontTable[i].PSFont     = NULL;
         FontTable[i].AmigaFont  = NULL;
      }
      
      /* First look in this directory */
      if((fh = (struct FileHandle *)Open("AMPlot.ftrans",   MODE_OLDFILE))==NULL)
      {
         /* Then in the S: directory */  
         fh  = (struct FileHandle *)Open("s:AMPlot.ftrans", MODE_OLDFILE);
      }

      /* If we opened the file read and process it */
      if(fh)
      {
         iobuff.firstcall = TRUE;
         while(mygetsbuff(fh, buffer, MAXBUFF, &iobuff) > 0)
         {
            if(((FontTable[ntrans].PSFont    = 
                          (char *)malloc(80 * sizeof(char)))==NULL)
            || ((FontTable[ntrans].AmigaFont = 
                          (char *)malloc(80 * sizeof(char)))==NULL))
            {
               ReqMessage(MainWind,"No memory for font translation",0);
               break;
            }
            nvalues = sscanf(buffer,"%s %s %d",FontTable[ntrans].PSFont,
                                               FontTable[ntrans].AmigaFont,
                                               &(FontTable[ntrans].HPGLFont));

            /* check if no HPGLFont was given */
            if(nvalues == 2)  FontTable[ntrans].HPGLFont = 0; 
            
            if(nvalues == 2 || nvalues == 3)
            {
               if(++ntrans > MAXTRANS)
               {
                  ntrans--;
                  sprintf(buffer,"Maximum = %d",MAXTRANS);
                  ReqMessage2(MainWind,"Too many font translations!",buffer,0);
               }
            }
         }
         Close((BPTR)fh);
      }
   }
   
   
   /* Copy the PS font and downcase it into the Amiga fontname */
   StringToLower(stext->PSFont,stext->AmigaFont);
   ptr = KillLeadSpaces(stext->AmigaFont);
   memmove(stext->AmigaFont, ptr, strlen(ptr)+1);  /* Overlap (10.12.26) */
      
   done = FALSE;

   if(ntrans)     /* If we've got any translations, use them   */
   {
      for(i=0; i<ntrans; i++)
      {
         /* Down case the table PS fontname into buffer */
         StringToLower(FontTable[i].PSFont, buffer);
         ptr = KillLeadSpaces(buffer);
         memmove(buffer, ptr, strlen(ptr)+1);   /* Overlap (10.12.26) */
         
         /* If they're the same, copy in the Amiga name from the table */
         if(!strcmp(stext->AmigaFont, buffer))
         {
            strcpy(stext->AmigaFont, FontTable[i].AmigaFont);
            HPGLFont = FontTable[i].HPGLFont;
            done = TRUE;
            break;
         }
      }
   }
   
   if(!done)      /* Use our simple default translation scheme */
   {
      /* End the string if there is a space, a . or a - */
      for(i=0; stext->AmigaFont[i] && i<MAXBUFF; i++)
      {
#ifdef __linux__
         /* 10.12.26 Not at a -: the style, which the screen fonts use  */
         if(stext->AmigaFont[i] == ' ' || 
            stext->AmigaFont[i] == '.')
#else
         if(stext->AmigaFont[i] == ' ' || 
            stext->AmigaFont[i] == '.' || 
            stext->AmigaFont[i] == '-')
#endif
         {
            stext->AmigaFont[i]='\0';
            break;
         }
      }
      HPGLFont = 0;
   }
   
   /* Append the .font part */
   strncat(stext->AmigaFont, ".font", MAXBUFF-strlen(stext->AmigaFont));
   
   return(HPGLFont);
}

/***************************************************************************/
/*>int *GetFontSizes(char *fontname, int *nsizes)
   ----------------------------------------------
   Takes a fontname and returns an array of integers representing the
   sizes in which this font is available. Once finished with the array
   the caller should free() it.
   
   05.05.92 Original
   13.07.92 Now keeps available sizes list, so disk access only happens 
            once for each fontname.
*/
static int *GetFontSizes(char *fontname,
                         int  *nsizes)
{
   struct AvailFonts       *af            = NULL;
   struct AvailFontsHeader *afh           = NULL;
   
   int                     afShortage,
                           afSize,
                           j,
                           *fontlist      = NULL;
   AVAILFONT               *f;
   
   if(AvailableFonts)   /* We've already got some info, so check it */
   {
      for(f=AvailableFonts; f; NEXT(f))
      {
         if(!strcmp(fontname, f->name))
         {
            /* We've found this fontname previously. Allocate an array
               to return and copy the previously found data.
            */
            *nsizes = f->nsizes;

            if((fontlist = (int *)malloc(*nsizes * sizeof(int))) == NULL)
            {
               *nsizes = 0;
               return(NULL);
            }
            for(j=0; j<*nsizes; j++) fontlist[j] = f->sizes[j];
                        
            /* Now return the list of sizes */
            return(fontlist);
         }
      }
   }
   
   /* Initialise number of sizes to 0 */
   *nsizes = 0;
      
   /* Get the available fonts list */
   afSize = 400;
   do
   {
      afh = (struct AvailFontsHeader *)AllocMem(afSize, 0);
      if(afh)
      {
         /* AvailFonts() returns the shortfall in size of the buffer */
         afShortage = AvailFonts((STRPTR)afh, (LONG)afSize, AFF_MEMORY|AFF_DISK);
         if(afShortage)
         {
            FreeMem(afh, afSize);
            afSize += afShortage;
         }
      }
      else
      {
         return(NULL);  /* No memory */
      }
   }  while(afShortage);
   
   
   /* If we got the list */
   if(afh)
   {
      /* First of the availfonts */
      af = (struct AvailFonts *) &afh[1];
      
      /* Count number of sizes available */
      for(*nsizes=0, j=0; j<afh->afh_NumEntries; j++, af++)
      {
         if(!(af->af_Attr.ta_Flags & FPF_REMOVED))
         {
            /* If font not removed from system */
            if(!strcmp(af->af_Attr.ta_Name, fontname)) (*nsizes)++;
         }
      }
      
      if(*nsizes)
      {
         /* Allocate memory for font list */
         if((fontlist = (int *)malloc(*nsizes * sizeof(int))) == NULL)
         {
            *nsizes = 0;
            return(NULL);
         }
         
         /* Step through list again, filling in array of sizes */
         af = (struct AvailFonts *) &afh[1];
         for(*nsizes=0, j=0; j<afh->afh_NumEntries; j++, af++)
         {
            if(!(af->af_Attr.ta_Flags & FPF_REMOVED))
            {
               /* If font not removed from system */
               if(!strcmp(af->af_Attr.ta_Name, fontname))
                  fontlist[(*nsizes)++] = af->af_Attr.ta_YSize;
            }
         }
      }
      
      FreeMem(afh, afSize);
   }


   if(*nsizes)
   {
      /* Add this information into our list of fonts already checked */
      if(AvailableFonts != NULL)
      {
         /* Move to end of list and add another entry */
         f = AvailableFonts;
         LAST(f);
         ALLOCNEXTPREV(f, AVAILFONT);
         
         if(f != NULL)
         {
            /* We got some memory, copy in the information */
            f->nsizes = *nsizes;
            strcpy(f->name, fontname);
            if((f->sizes = (int *)malloc(*nsizes * sizeof(int))) == NULL)
            {
               f->prev->next = NULL;
               free(f);
            }
            for(j=0; j<*nsizes; j++) f->sizes[j] = fontlist[j];
         }
      }
      else
      {
         INITPREV(AvailableFonts, AVAILFONT);
         if(AvailableFonts != NULL)
         {
            /* We got some memory, copy in the information */
            AvailableFonts->nsizes = *nsizes;
            strcpy(AvailableFonts->name, fontname);
            if((AvailableFonts->sizes = 
               (int *)malloc(*nsizes * sizeof(int))) == NULL)
            {
               free(AvailableFonts);
               AvailableFonts = NULL;
            }
            else
            {
               for(j=0; j<*nsizes; j++) 
                  AvailableFonts->sizes[j] = fontlist[j];
            }
         }
      }
   }
   
   return(fontlist);
}

/***************************************************************************/
/*>FreeAmigaFonts(void)
   --------------------
   Closes all the fonts opened by calls to SetAmigaFont and frees allocated
   memory.
   06.05.92 Original
   13.07.92 Now clears the available size list as well
*/
int FreeAmigaFonts(void)
{
   LOADEDFONT  *p;                              /* Font pointer            */
   AVAILFONT   *f;                              /* Avail size list pointer */

   /* Close all the fonts in the list        */
   for(p=fontlist; p; NEXT(p))
      if(p->font) CloseFont(p->font);

   /* Free the linked list                   */
   FREELIST(fontlist, LOADEDFONT);
   fontlist = NULL;

   /* Free the size list for each fontname   */
   for(f=AvailableFonts; f; NEXT(f))
      free(f->sizes);
   FREELIST(AvailableFonts, AVAILFONT);
   AvailableFonts = NULL;

   return(0);
}
   
/***************************************************************************/
/*>SetAmigaFont(struct Window *wind, char *AmigaFont, int  ReqSize,
                char *DefFont)
   ----------------------------------------------------------------
   Sets an Amiga screen font, first opening it, if necessary. Maintains
   a list of fonts which have already been opened.

   05.05.92 Original
   06.05.92 Clear pointer on failed return
   10.07.92 Removed calls to WaitPointer()
   13.07.92 Added the DefFont parameter and recursion with the default
            font if the first requested font not found. Now returns 1
            if failed, rather than Die()'ing. (Still Die()'s if no
            memory.) Now reads os version from IntuitionBase rather than
            from display.osversion for portability to other s/w
   10.12.26 ThisFont.ta_Name is pointed at the name each time, not
            strcpy()'d into: it pointed at the first name opened, so
            later names overwrote that, and if the first was the
            default font (a string constant) after a font was not
            found, they overwrote the constant.
*/
int SetAmigaFont(struct Window *wind,      /* Window in which to set font      */
                 char          *AmigaFont, /* Requested font                   */
                 int           ReqSize,    /* Requested size                   */
                 char          *DefFont)   /* Fall back default font           */
{

   int                     *AvailSizes = NULL,  /* Sizes available         */
                           i,                   /* Counter                 */
                           nsizes,              /* Number of sizes         */
                           diff,                /* Avail vs. requested size*/
                           mindiff     = 999,   /* Lowest difference       */
                           BestSize;            /* Best font size          */
   struct TextFont         *FontPtr;            /* Font pointer            */
   static struct TextAttr  ThisFont;            /* Text attribute          */
   LOADEDFONT              *p;                  /* Font pointer            */
   
   static int              nfonts      = 0;     /* Number of fonts loaded  */
   struct RastPort         *RasP;               /* RastPort for the window */
   
   /* Find window's rastport */
   RasP = wind->RPort;

   if(nfonts)   /* If we've got any fonts in our fontlist */
   {
      /* Check the list */
      if((FontPtr = (struct TextFont *)infontlist(AmigaFont,ReqSize))==NULL)
      {
         /*** We haven't got this font ***/
         
         /* If we haven't got scalable fonts, get the nearest available 
            font size
         */
         BestSize = ReqSize;
         if(IntuitionBase->LibNode.lib_Version < 36)
         {
            /* Get list of available sizes for this font */
            if((AvailSizes = GetFontSizes(AmigaFont, &nsizes)) == NULL)
            {
               if(!strcmp(DefFont,AmigaFont))
               {
                  char buffer[80];
                  sprintf(buffer,"You must install the %s font!",DefFont);
                  ReqMessage(wind,buffer,0);
                  return(1);
               }
               else
               {
                  /* We didn't find this font, so recurse asking for
                     the default font
                  */
                  SetAmigaFont(wind,DefFont,ReqSize,DefFont);
                  return(0);
               }
            }
      
            for(i=0; i<nsizes; i++)
            {
               diff = abs((ReqSize-AvailSizes[i]));
               if(diff<mindiff)
               {
                  mindiff  = diff;
                  BestSize = AvailSizes[i];
               }
            }
            
            free(AvailSizes);
         }

         /* Set up the text attribute structure */
         ThisFont.ta_Name = AmigaFont;               /* 10.12.26 */
         ThisFont.ta_YSize = BestSize;
         ThisFont.ta_Style = 0;
         ThisFont.ta_Flags = 0;

         /* Attempt to open this font from disk */
         if((FontPtr = (struct TextFont *)OpenDiskFont(&ThisFont)) == NULL)
         {
            if(!strcmp(DefFont,AmigaFont))
            {
               char buffer[80];
               sprintf(buffer,"You must install the %s font!",DefFont);
               ReqMessage(wind,buffer,0);
               return(1);
            }
            else
            {
               /* We didn't find this font, so recurse asking for
                  the default font
               */
               SetAmigaFont(wind,DefFont,ReqSize,DefFont);
               return(0);
            }
         }

         /* Add this font to our list */
         for(p=fontlist;p->next;NEXT(p));          /* Move to end of list  */
         ALLOCNEXTPREV(p,LOADEDFONT);              /* Add another item     */
         if(p==NULL) Die("No memory for fonts");

         /* Setup this item in the list */
         strcpy(p->name,AmigaFont);
         p->ReqSize  = ReqSize;
         p->Size     = BestSize;
         p->font     = FontPtr;
         
         nfonts++;
      }
   }
   else  /* We haven't got _any_ fonts in the list */
   {
      /* If we haven't got scalable fonts, get the nearest available 
         font size
      */
      BestSize = ReqSize;
      if(IntuitionBase->LibNode.lib_Version < 36)
      {
         /* Get list of available sizes for this font */
         if((AvailSizes = GetFontSizes(AmigaFont, &nsizes)) == NULL)
         {
            if(!strcmp(DefFont,AmigaFont))
            {
               char buffer[80];
               sprintf(buffer,"You must install the %s font!",DefFont);
               ReqMessage(wind,buffer,0);
               return(1);
            }
            else
            {
               /* We didn't find this font, so recurse asking for
                  the default font
               */
               SetAmigaFont(wind,DefFont,ReqSize,DefFont);
               return(0);
            }
         }
   
         for(i=0; i<nsizes; i++)
         {
            diff = abs((ReqSize-AvailSizes[i]));
            if(diff<mindiff)
            {
               mindiff  = diff;
               BestSize = AvailSizes[i];
            }
         }
         
         free(AvailSizes);
      }

      /* Set up the text attribute structure */
      ThisFont.ta_Name  = AmigaFont;
      ThisFont.ta_YSize = BestSize;
      ThisFont.ta_Style = 0;
      ThisFont.ta_Flags = 0;

      /* Attempt to open this font from disk */
      if((FontPtr = (struct TextFont *)OpenDiskFont(&ThisFont)) == NULL)
      {
         if(!strcmp(DefFont,AmigaFont))
         {
            char buffer[80];
            sprintf(buffer,"You must install the %s font!",DefFont);
            ReqMessage(wind,buffer,0);
            return(1);
         }
         else
         {
            /* We didn't find this font, so recurse asking for
               the default font
            */
            SetAmigaFont(wind,DefFont,ReqSize,DefFont);
            return(0);
         }
      }

      /* Initialise our list */
      INITPREV(fontlist,LOADEDFONT);

      /* Copy in the data */
      strcpy(fontlist->name,AmigaFont);
      fontlist->ReqSize  = ReqSize;
      fontlist->Size     = BestSize;
      fontlist->font     = FontPtr;
         
      nfonts++;
   }
      
   /* Now we can actually set up the font */
   SetFont(RasP,FontPtr);

   return(0);
}

/***************************************************************************/
/*>struct TextFont *infontlist(char *name, int size)
   --------------------------------------------------------------------
   Searches through the loaded font list for the requested font and size.
   If found, returns the pointer to the TextFont, otherwise returns NULL.
   05.05.92 Original
   13.07.92 Removed flist parameter and made static. This routine is only
            used locally and the fontlist is a static global so is
            accessible to this routine.
   
*/
static struct TextFont *infontlist(char       *name,  /* Requested font    */
                                   int        size)   /* Requested size    */
{
   LOADEDFONT *p;
   
   for(p=fontlist; p; NEXT(p))
   {
      if(!strcmp(p->name, name) && p->ReqSize == size)
         return(p->font);
   }
   
   return(NULL);
}


