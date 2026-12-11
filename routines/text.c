/***************************************************************************

   Program:    
   File:       Text.c
   
   Version:    V1.6
   Date:       06.02.91
   Function:   Create an IntuiText structure
   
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
   Routines to ease use of text under Intuition.

****************************************************************************

   Usage:
   ======
   CreateIText(str,left,top,mesg)
   Output:  struct IntuiText  *str     Pointer to IntuiText structure
                                       (Must have been allocated)
   Input:   SHORT             left     Position of string
                              top
            UBYTE             *mesg    Character string

   Creates an IntuiText structure from a character string using Topaz80
   and JAM1 drawing mode.
----------------------------------------------------------------------------
   ReqMessage(wind,string,flag)
   Input:   struct Window     *wind    Pointer to a window
            char              *string  Character string
            int               flag     0: Only OK prompts displayed
                                       1: OK and CANCEL prompts displayed
   Returns: 1 if OK, 0 if CANCEL

   Displays an auto-requester with the given text
----------------------------------------------------------------------------
   ReqMessage2(wind,string1,string2,flag)
   Input:   struct Window     *wind    Pointer to a window
            char              *string1 Character string
            char              *string2 Character string
            int               flag     0: Only OK prompts displayed
                                       1: OK and CANCEL prompts displayed
   Returns: 1 if OK, 0 if CANCEL

   Displays an auto-requester with two lines of text
----------------------------------------------------------------------------
   ReqMessage3(wind,string1,string2,string3,flag)
   Input:   struct Window     *wind    Pointer to a window
            char              *string1 Character string
            char              *string2 Character string
            char              *string3 Character string
            int               flag     0: Only OK prompts displayed
                                       1: OK and CANCEL prompts displayed
   Returns: 1 if OK, 0 if CANCEL

   Displays an auto-requester with three lines of text
----------------------------------------------------------------------------
   ReqMessage4(wind,string1,string2,string3,string4,flag)
   Input:   struct Window     *wind    Pointer to a window
            char              *string1 Character string
            char              *string2 Character string
            char              *string3 Character string
            char              *string4 Character string
            int               flag     0: Only OK prompts displayed
                                       1: OK and CANCEL prompts displayed
   Returns: 1 if OK, 0 if CANCEL

   Displays an auto-requester with four lines of text
----------------------------------------------------------------------------
   CheckExt(wind,string,ext)
   Input:   struct Window     *wind    Pointer to window for requester
            char              *string  Filename
                              *ext     Required extension
   Returns: 1 if OK, 0 if not
   
   Checks a filename for a particular extension. Returns 1 if correct match.
   Otherwise, puts up a requester and returns 1 or 0 depending on the user's
   response to the requester.
****************************************************************************

   Revision History:
   =================
   V1.1     15.02.91
   Added ReqMessage();

   V1.2     28.02.91
   Gap on either side of message increased in ReqMessage() for V1.3

   V1.3     05.03.91
   Added ReqMessage2(), etc.

   V1.4     19.03.91
   Added CheckExt()

   V1.5     31.10.91
   Changed ReqMessage() et al. to use MyAutoRequest()
   
   V1.6     28.05.92
   ANSIed, static'd and changed to use STSAutoRequest()
   11.12.26 Function definitions in ANSI style: return types given (int
            where there was none), parameters declared in the list

***************************************************************************/

#include <exec/types.h>
#include <intuition/intuition.h>
#include <string.h>
#include <stdio.h>

#include "MyLib:AmigaSupp.h"
#include "MyLib:general.h"

#define max(a,b) (((a)>(b)) ? (a) : (b))

static struct TextAttr CIT_TOPAZ80 = {
   (STRPTR)"topaz.font",
   TOPAZ_EIGHTY,0,0
};

/* Build a string into an IntuiText structure */
int CreateIText(struct IntuiText  *str,
                SHORT             left,
                SHORT             top,
                UBYTE             *mesg)
{
   str->FrontPen  = 0;
   str->BackPen   = 1;
   str->DrawMode  = JAM1;
   str->LeftEdge  = left;
   str->TopEdge   = top;
   str->ITextFont = &CIT_TOPAZ80;
   str->IText     = mesg;
   str->NextText  = NULL;
   return(0);
}
/**************************************************************************/
int ReqMessage(struct Window *wind,
               char          *string,
               int           flag)
{
   struct IntuiText  IText,
                     OK,
                     CANCEL;
   int               clen,
                     plen;
   
   
   CreateIText(&IText,30,25,string);
   CreateIText(&OK,AUTOLEFTEDGE,AUTOTOPEDGE,"OK");
   CreateIText(&CANCEL,AUTOLEFTEDGE,AUTOTOPEDGE,"CANCEL");
   clen = strlen(string);
   plen = clen * 8;
   
   if(flag)
      return(STSAutoRequest(wind,&IText,&OK,&CANCEL,NULL,NULL,plen+60,100));
   else
      return(STSAutoRequest(wind,&IText,&OK,&OK,NULL,NULL,plen+60,100));
   
   return(0);
}
/**************************************************************************/
int ReqMessage2(struct Window *wind,
                char          *string1,
                char          *string2,
                int           flag)
{
   struct IntuiText  IText1,
                     IText2,
                     OK,
                     CANCEL;
   int               clen,
                     plen,
                     offset = 32;
   
   clen = max(strlen(string1),strlen(string2));
   plen = clen * 8;

   CreateIText(&IText1,offset+4*(clen-strlen(string1)),25,string1);
   CreateIText(&IText2,offset+4*(clen-strlen(string2)),35,string2);
   IText1.NextText = &IText2;

   CreateIText(&OK,AUTOLEFTEDGE,AUTOTOPEDGE,"OK");
   CreateIText(&CANCEL,AUTOLEFTEDGE,AUTOTOPEDGE,"CANCEL");
   
   if(flag)
      return(STSAutoRequest(wind,&IText1,&OK,&CANCEL,NULL,NULL,plen+64,110));
   else
      return(STSAutoRequest(wind,&IText1,&OK,&OK,NULL,NULL,plen+64,110));
   
   return(0);
}
/**************************************************************************/
int ReqMessage3(struct Window *wind,
                char          *string1,
                char          *string2,
                char          *string3,
                int           flag)
{
   struct IntuiText  IText1,
                     IText2,
                     IText3,
                     OK,
                     CANCEL;
   int               clen,
                     plen,
                     offset = 32;
   
   clen = max(strlen(string1),strlen(string2));
   clen = max(clen,strlen(string3));
   plen = clen * 8;

   CreateIText(&IText1,offset+4*(clen-strlen(string1)),25,string1);
   CreateIText(&IText2,offset+4*(clen-strlen(string2)),35,string2);
   CreateIText(&IText3,offset+4*(clen-strlen(string3)),45,string3);
   IText1.NextText = &IText2;
   IText2.NextText = &IText3;

   CreateIText(&OK,AUTOLEFTEDGE,AUTOTOPEDGE,"OK");
   CreateIText(&CANCEL,AUTOLEFTEDGE,AUTOTOPEDGE,"CANCEL");
   
   if(flag)
      return(STSAutoRequest(wind,&IText1,&OK,&CANCEL,NULL,NULL,plen+64,120));
   else
      return(STSAutoRequest(wind,&IText1,&OK,&OK,NULL,NULL,plen+64,120));
   
   return(0);
}
/**************************************************************************/
int ReqMessage4(struct Window *wind,
                char          *string1,
                char          *string2,
                char          *string3,
                char          *string4,
                int           flag)
{
   struct IntuiText  IText1,
                     IText2,
                     IText3,
                     IText4,
                     OK,
                     CANCEL;
   int               clen,
                     plen,
                     offset = 32;
   
   clen = max(strlen(string1),strlen(string2));
   clen = max(clen,strlen(string3));
   clen = max(clen,strlen(string4));
   plen = clen * 8;

   CreateIText(&IText1,offset+4*(clen-strlen(string1)),25,string1);
   CreateIText(&IText2,offset+4*(clen-strlen(string2)),35,string2);
   CreateIText(&IText3,offset+4*(clen-strlen(string3)),45,string3);
   CreateIText(&IText4,offset+4*(clen-strlen(string4)),55,string4);
   IText1.NextText = &IText2;
   IText2.NextText = &IText3;
   IText3.NextText = &IText4;

   CreateIText(&OK,AUTOLEFTEDGE,AUTOTOPEDGE,"OK");
   CreateIText(&CANCEL,AUTOLEFTEDGE,AUTOTOPEDGE,"CANCEL");
   
   if(flag)
      return(STSAutoRequest(wind,&IText1,&OK,&CANCEL,NULL,NULL,plen+64,130));
   else
      return(STSAutoRequest(wind,&IText1,&OK,&OK,NULL,NULL,plen+64,130));
   
   return(0);
}

/**************************************************************************/
int CheckExt(struct Window *wind,
             char          *string,
             char          *ext)
{
   int   extl     = strlen(ext),
         strl     = strlen(string),
         retval   = 1;
   char  buffer[80],
         buff1[255],
         buff2[20];
         
   StringToUpper(string,buff1);
   StringToUpper(ext,   buff2);
         
   if(strncmp(buff2,buff1+(strl-extl),extl))
   {
      sprintf(buffer,"File does not have %s extension",ext);
      retval = ReqMessage3(wind,buffer," ","Select it anyway?",1);
   }
   
   return(retval);
}
