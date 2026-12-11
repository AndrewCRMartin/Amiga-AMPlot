/***************************************************************************

   Program:    test.c
   File:       test.c
   
   Version:    V1.1
   Date:       13.12.91
   Function:   Test rxil_shell routines
   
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
   
   Tests the rxil_shell routines. Opens a Rexx port called REXX_TEST_#1
   and receives messages from it.

   Commands accepted are:

   hello    Prints a hello message
   quit     Exits from the test program
   bye      Refuses to exit (!)
   sausage  Expects a numeric parameter
   command  Launches a command macro back to Rexx. Optionally the command
            may be sent as a parameter.
   func     Launches a function macro back to Rexx. Optionally the function
            with its parameters may be sent as parameters to func.

****************************************************************************

   Usage:
   ======

****************************************************************************

   Revision History:
   =================
   V1.1     06.04.92
   Changed to match rxil_shell V1.1.
   cmd_launch_func() correctly checks returns.
   11.12.26 Function definitions in ANSI style: return types given (int
            where there was none), parameters declared in the list

***************************************************************************/
/* Includes
*/

#include "rxil.h"

#include <graphics/gfxbase.h>
#include <libraries/dos.h>

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>

#ifdef LATTICE
#include <proto/intuition.h>
#endif

#include "mylib:parse.h"

/************************************************************************/
/* Prototypes
*/
void SetupParser(void);
void Die(char *mesg);
void OpenLibraries(void);
void eventloop(void);
void CloseLibraries(void);
void cleanup(void);
void Interpret(char *buffer);
int  main(void);

/* Note: these ones are *required* since they are referenced in the
   command table.
*/
void rexx_parse(struct RexxMsg *rexxmsg);
void cmd_launch_cmd(struct RexxMsg *rexxmsg);
void cmd_launch_func(struct RexxMsg *rexxmsg);

/************************************************************************/
/* General & Intuition Externs
*/

struct   IntuitionBase  *IntuitionBase = NULL;
struct   GfxBase        *GfxBase       = NULL;

BOOL                    finished       = FALSE;

/************************************************************************/
/* REXX-specific externs
*/

struct RxilFunction rexx_cmd_table[] = {
   { "hello",  &rexx_parse,      0, 10,   FALSE,   RXIL_PUBLIC },
   { "quit",   &rexx_parse,      0, 10,   FALSE,   RXIL_PUBLIC },
   { "bye",    &rexx_parse,      0, 10,   FALSE,   RXIL_PUBLIC },
   { "sausage",&rexx_parse,      0, 10,   FALSE,   RXIL_PUBLIC },
   { "command",&cmd_launch_cmd,  0,  1,   FALSE,   RXIL_PUBLIC },
   { "func",   &cmd_launch_func, 0, 16,   FALSE,   RXIL_PUBLIC },
   /* Mark end-of-table */
   { NULL,     NULL,             0,  0,   FALSE,   0           }
};

extern char *Rexx_return;

/************************************************************************/
/* Globals for command parser
*/

#define NCOMM        4
#define MAXSTRPARAM 10
#define MAXNUMPARAM 10
#define MAXSTRLEN   80

KeyWd keywords[NCOMM];           /* Array to store keywords             */
char  *strparam[MAXSTRPARAM];    /* Array for returned strings          */
float floatparams[MAXNUMPARAM];  /* Array for returned numbers          */

/************************************************************************/
/* Set up the command parser
*/
void SetupParser(void)
{
   int i;
   
   /* Initialise returned string array */
   for(i=0; i<MAXSTRPARAM; i++)
      strparam[i] = (char *)malloc(MAXSTRLEN * sizeof(char));

   /* Construct the keywords */
   MAKEKEY(keywords[0],"HELLO",     NUMBER,0);
   MAKEKEY(keywords[1],"QUIT",      STRING,0);
   MAKEKEY(keywords[2],"BYE",       NUMBER,0);
   MAKEKEY(keywords[3],"SAUSAGE",   NUMBER,1);
}

/************************************************************************/
/* Die with message
*/
void Die(char *mesg)
{
   ReqMessage(NULL,mesg,0);
   cleanup();

   exit(0);
}

/************************************************************************/
/* Open Intuition and Graphics
*/
void OpenLibraries( void )
{
   /* Intuition */
   if(!(IntuitionBase = (struct IntuitionBase *)
                        OpenLibrary("intuition.library", 33)))
      Die("Unable to open the Intuition Library.");

   /* Graphics */
   if(!( GfxBase = (struct GfxBase *)
                   OpenLibrary("graphics.library", 33)))
      Die("Unable to open the Graphics Library");
}


/************************************************************************/
void eventloop(void)
{
   ULONG flags;

   /* Sit in a loop until the finished flag is set */
   while(!finished)
   {
      /* Wait on the appropriate bit */
      flags = Wait( RXIL_WAITFLAG );

      /* If it was REXX which woke us up, check the port */
      if(FlagIsSet(flags, RXIL_WAITFLAG))
      {
         RxilCheckPort();

         ProcessReturns();
         
         if(Rexx_return != NULL)
         {
            printf("Function macro returned %s\n",Rexx_return);

            /* Notify that we've used the return value */
            RexxReturnUsed();
         }
      }
   }
}

/************************************************************************/
void CloseLibraries(void)
{
   if(IntuitionBase) CloseLibrary((struct Library *)IntuitionBase);
   if(GfxBase)       CloseLibrary((struct Library *)GfxBase);
}

/************************************************************************/
void cleanup(void)
{
   CloseREXX(NULL,1);
   CloseLibraries();
}

/************************************************************************/
void rexx_parse(struct RexxMsg *rexxmsg)
{
   char  buffer[200];
   
   BuildComLine(buffer);      /* Rebuild command line                   */
   Interpret(buffer);         /* Our normal string interpreting routine */
}

/************************************************************************/
void Interpret(char *buffer)
{
   int key;
   
   key = parse(buffer,NCOMM,keywords,floatparams,strparam);
   
   switch(key)
   {
   case PARSE_ERRC:
   case PARSE_ERRP:
      ReqMessage2(NULL,"Error in command:",buffer,0);
      break;
   case PARSE_COMMENT:
      break;
   case 0:        /* hello    */
      printf("Hello everyone!\n");
      break;
   case 1:        /* quit     */
      printf("OK. I'm quitting\n");
      finished = TRUE;
      break;
   case 2:        /* bye      */
      printf("Bye? No way! Quit, if you really want to go.\n");
      break;
   case 3:        /* sausage  */
      printf("and chips!\nBye the way, the parameter was %f\n",floatparams[0]);
      break;
   default:
      break;
   }
}

/************************************************************************/
/* Main program
*/

int main(void)
{
   OpenLibraries();
   SetupParser();

   /*           portname    extn.     console   synch commtab         startup */
   if(SetupREXX("REXX_TEST",(char *)0,(char *)1,0,    rexx_cmd_table, NULL))
      eventloop();
   else
      ReqMessage(NULL,"Unable to initialise ARexx",0);

   cleanup();
}   


/************************************************************************/
/* Launch a command
*/

void cmd_launch_cmd(struct RexxMsg *rexxmsg)
{
   static   char     buf[100];

   if(RXIL_ARGC > 1)
   {
      strcpy(buf,RXIL_ARGV(1));
   }
   else
   {
      printf("Cmd launch command: ");
      gets(buf);
   }

   LaunchCmd(buf);
}

/************************************************************************/
/* Launch a function
*/
void cmd_launch_func(struct RexxMsg *rexxmsg)
{
   int   i;
   char  buffer[104];

   if(RXIL_ARGC > 1)
   {
      /* Copy in the function name */
      if(SetFuncParam(0, RXIL_ARGV(1)))
      {
         ReqMessage(NULL,"No memory for function launch",0);
         return;
      }
      
      /* Copy in the parameters */
      for(i=1; i<RXIL_ARGC; i++)
         if(SetFuncParam(i, RXIL_ARGV((i+1)) ))
         {
            ReqMessage(NULL,"No memory for function launch",0);
            return;
         }
   }
   else
   {
      printf("Cmd launch function:");
      gets(buffer);
      if(SetFuncParam(0, buffer))
      {
         ReqMessage(NULL,"No memory for function launch",0);
         return;
      }
      for(i=1; i<16; i++)
      {
         printf("Enter arg %d: ", i);
         gets(buffer);
         if(strlen(buffer) == 0) break;

         if(SetFuncParam(i, buffer))
         {
            ReqMessage(NULL,"No memory for function launch",0);
            return;
         }
      }
   }

   LaunchFunc();
}
