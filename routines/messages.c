/****************************************************************************

   Program:    
   File:       messages.c
   
   Version:    V1.2
   Date:       01.07.92
   Function:   
   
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

   This program is not in the public domain, but it may be freely copied
   and distributed for no charge providing this header is included.
   The code may be modified as required, but any modifications must be
   documented so that the person responsible can be identified. If someone
   else breaks this code, I don't want to be blamed for code that does not
   work! The code may not be sold commercially without prior permission from
   the author, although it may be given away free with commercial products,
   providing it is made clear that this program is free and that the source
   code is provided with the program.

*****************************************************************************

   Description:
   ============
   This file contains routines to handle an output only message window and
   an input console window.
   The Intuition and DOS libraries should be open before using these
   routines.

*****************************************************************************

   Usage:
   ======

*****************************************************************************

   Revision History:
   =================
   
   V1.1  05.10.92 Added input window.
   V1.2  13.07.93 Compiles cleanly under SAS/C V6.3
   11.12.26 Function definitions in ANSI style: return types given (int
            where there was none), parameters declared in the list

****************************************************************************/
/* Includes
*/
#include <stdio.h>

#include <proto/all.h>
#include <sts/stslib.h>
#include <dos/dos.h>

#include "m:MyIO.h"

/***************************************************************************/
/* Prototypes
*/
#ifndef DOPROTOS
#include "m:messages.h"   /* Prototypes */
#endif

/***************************************************************************/
/* Statics
*/
static struct Window       *OutWind    = NULL;  /* Window                  */
static struct MsgPort      *OutPort    = NULL;  /* Message port            */
static struct IOStdReq     *OutMsg     = NULL;  /* I/O request block       */
static struct Window       *InWind     = NULL;  /* Window                  */
static struct MsgPort      *InPort     = NULL;  /* Message port            */
static struct IOStdReq     *InMsg      = NULL;  /* I/O request block       */
static int                 UseAmigaDOS = FALSE; /* Use CON: for input      */
static struct FileHandle   *CONfh      = NULL;  /* CON: file handle        */

/***************************************************************************/
/*>CreateMessageWindow(struct Screen *scrn, char *title, char *portname,
                       int left, int top, int width, int height)
   ---------------------------------------------------------------------
   Opens a window of the given dimensions and attaches a console for output.
   Returns  0 if OK,
            1 if unable to open message window, or to attach console
   
   01.07.92 Original
   13.07.92 Window sent to back once created.
*/
int CreateMessageWindow(struct Screen   *scrn,
                        char            *title,
                        char            *portname,
                        int             left,
                        int             top,
                        int             width,
                        int             height)
{
   struct NewWindow  *nw;
   
   /* Create the message port       */
   if((OutPort = (struct MsgPort *)CreatePort(portname,0)) == NULL)
      return(1);
      
   /* Create I/O Request block      */
   if((OutMsg  = (struct IOStdReq *)CreateStdIO(OutPort)) == NULL)
      return(1);
   
   /* Build the NewWindow structure */
   nw = BuildWindow(scrn,left,top,width,height,title,0,0);
   /* We want no IDCMP messages     */
   nw->IDCMPFlags = 0L;
   /* We don't want to activate the window */
   nw->Flags &= ~WFLG_ACTIVATE;
   
   /* Open the window               */
   if((OutWind = OpenWindow(nw)) == NULL)
      return(1);
    
   WindowToBack(OutWind);
      
   /* Attach console to window      */
   OutMsg->io_Data   = (APTR)OutWind;
   OutMsg->io_Length = sizeof(*OutWind);
   if(OpenDevice("console.device",0,(struct IORequest *)OutMsg,0))
      return(1);
   
   return(0);
}

/***************************************************************************/
/*>RemoveMessageWindow(void)
   -------------------------
   Closes the console and removes the message window.

   01.07.92 Original
*/
int RemoveMessageWindow(void)
{
   if(OutMsg)  CloseDevice((struct IORequest *)OutMsg);
   if(OutMsg)  DeleteStdIO(OutMsg);
   if(OutPort) DeletePort(OutPort);
   
   if(OutWind) CloseWindow(OutWind);
   
   OutMsg  = NULL;
   OutPort = NULL;
   OutWind = NULL;
   
   return(0);
}

/***************************************************************************/
/*>WriteMessage(char *text)
   ------------------------
   Writes a message to the message console window.

   01.07.92 Original
   13.07.92 Only does the WindowToFront() if the text doesn't start with a .
*/
int WriteMessage(char *text)
{
   OutMsg->io_Command = CMD_WRITE;
   OutMsg->io_Data = (APTR)text;
   OutMsg->io_Length = -1;
   
   DoIO((struct IORequest *)OutMsg);
   
   OutMsg->io_Command = CMD_WRITE;
   OutMsg->io_Data = (APTR)"\r\n";
   OutMsg->io_Length = -1;
   
   DoIO((struct IORequest *)OutMsg);
   
   if(text[0] != '.') WindowToFront(OutWind);
   
   return(0);
}

/***************************************************************************/
/*>WriteMessageNR(char *text)
   --------------------------
   Writes a message to the message console window. Doesn't do a return.

   05.10.92 Original based on WriteMessage()
*/
int WriteMessageNR(char *text)
{
   OutMsg->io_Command = CMD_WRITE;
   OutMsg->io_Data = (APTR)text;
   OutMsg->io_Length = -1;
   
   DoIO((struct IORequest *)OutMsg);
   
   if(text[0] != '.') WindowToFront(OutWind);
   
   return(0);
}

/***************************************************************************/
/*>CreateKeyboardWindow(struct Screen *scrn, char *title, char *portname,
                        int left, int top, int width, int height)
   ---------------------------------------------------------------------
   Opens a window of the given dimensions and attaches a console for input.
   If scrn is NULL, the CON: AmigaDOS device will be used rather than
   console.device since the window will be on the Workbench.
   Returns  0 if OK,
            1 if unable to open window, or to attach console
   
   05.10.92 Original
*/
int CreateKeyboardWindow(struct Screen   *scrn,
                         char            *title,
                         char            *portname,
                         int             left,
                         int             top,
                         int             width,
                         int             height)
{
   struct NewWindow  *nw;
   
   if(scrn == NULL)
   {
      char confile[160];
      
      sprintf(confile,"CON:%d/%d/%d/%d/%s",left,top,width,height,title);
      
      /* Try to open CON: AmigaDOS device */
      if((CONfh = (struct FileHandle *)Open(confile,MODE_READWRITE)) == NULL)
         return(1);
      
      UseAmigaDOS = TRUE;
   }
   else
   {
      /* Create the message port       */
      if((InPort = (struct MsgPort *)CreatePort(portname,0)) == NULL)
         return(1);
         
      /* Create I/O Request block      */
      if((InMsg  = (struct IOStdReq *)CreateStdIO(InPort)) == NULL)
         return(1);
      
      /* Build the NewWindow structure */
      nw = BuildWindow(scrn,left,top,width,height,title,0,0);
      /* We want no IDCMP messages     */
      nw->IDCMPFlags = 0L;
      /* We want to activate the window */
      nw->Flags |= WFLG_ACTIVATE;
      
      /* Open the window               */
      if((InWind = OpenWindow(nw)) == NULL)
         return(1);
       
      /* Attach console to window      */
      InMsg->io_Data   = (APTR)InWind;
      InMsg->io_Length = sizeof(*InWind);
      if(OpenDevice("console.device",0,(struct IORequest *)InMsg,0))
         return(1);
   }
   
   return(0);
}

/***************************************************************************/
/*>RemoveKeyboardWindow(void)
   -------------------------
   Closes the console and removes the keyboard window.

   05.10.92 Original
*/
int RemoveKeyboardWindow(void)
{
   if(UseAmigaDOS)
   {
      if(CONfh != NULL) Close((BPTR)CONfh);
      CONfh = NULL;
   }
   else
   {
      if(InMsg)  CloseDevice((struct IORequest *)InMsg);
      if(InMsg)  DeleteStdIO(InMsg);
      if(InPort) DeletePort(InPort);
      
      if(InWind) CloseWindow(InWind);
      
      InMsg  = NULL;
      InPort = NULL;
      InWind = NULL;
   }
   
   return(0);
}

/***************************************************************************/
/*>ReadKybd(char *prompt, char *text, int maxchar)
   -----------------------------------------------
   Reads a message from the keyboard console window.
   Returns number of characters read.

   The non-special version doesn't handle up arrow, etc.

   05.10.92 Original.
*/
int ReadKybd(char  *prompt, 
             char  *text, 
             int   maxchar)
{
   int   i = 0,
         len;
   
   if(UseAmigaDOS)
   {
      /* Write prompt */
      myputs(CONfh,prompt);
      
      /* Get string */
      i = mygets(CONfh,text,maxchar);
      
      text[--i] = '\0';
   }
   else
   {
      /* Write prompt */
      InMsg->io_Command = CMD_WRITE;
      InMsg->io_Data    = (APTR)prompt;
      InMsg->io_Length  = -1;
      DoIO((struct IORequest *)InMsg);
   
      for(i=0, text[0] = '\0'; text[i-1] != '\r'; )
      {
         InMsg->io_Command = CMD_READ;
         InMsg->io_Data    = (APTR)(text+i);
         InMsg->io_Length  = maxchar;
         DoIO((struct IORequest *)InMsg);
   
         len = (int)(InMsg->io_Actual);
   
         InMsg->io_Command = CMD_WRITE;
         InMsg->io_Data    = (APTR)(text+i);
         InMsg->io_Length  = len;
         DoIO((struct IORequest *)InMsg);
         
         if(text[i] == '\r')
         {
            InMsg->io_Command = CMD_WRITE;
            InMsg->io_Data    = (APTR)"\n";
            InMsg->io_Length  = 1;
            DoIO((struct IORequest *)InMsg);
         }
   
         i += len;
      }
   
      text[i-1] = '\0';
   }
   
   return(i);
}
