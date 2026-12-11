/* ACRM 30.11.90
   This routines attempts to open and use the asl library and V2.0 file
   requester. If unavailable, it uses Charlie Heath's file requester
   in the same way as my routine of 02.04.89

   It requires:
      Wind   A pointer to the Window on which the requester is to open
      Scr    A pointer to the Screen on which the requester is to open
      prompt A pointer to a prompt string
      fname  A pointer to a default filename (or NULL). The chosen
             filename will be returned here
      fdir   A pointer to a default directory (or NULL). The chosen
             directory will be returned here
      fbuff  Returns a pointer to the complete path and filename chosen

   The routine returns 1 if a file was selected
                       0 if the CANCEL gadget was chosen
*/




#include <exec/types.h>
#include <intuition/intuition.h>
#include <libraries/dosextens.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <exec/memory.h>
#include <libraries/dos.h>
#include <intuition/intuitionbase.h>
#include <libraries/asl.h>

#ifdef LATTICE
#include <clib/exec_protos.h>
#include <clib/dos_protos.h>
#include <clib/asl_protos.h>

/* #include "asl_pragmas.h" */

#ifdef STOP_C
int CXBRK(void) { return(0); }  /* Disable Lattice CTRL/C handling */
int chkabort(void) { return(0); }  /* really */
#endif

#endif /* LATTICE */

extern struct Library *IntuitionBase;
extern struct Library *AslBase;

/* for file requester */
BOOL   AslRequestTags( APTR request, ULONG tags, ...);



int GetAFile(struct Window *Wind,
             struct Screen *Scr,
             char *prompt,
             char *fname,
             char *fdir,
             char *fbuff)
{
   struct FileRequester *freq = NULL;
   
   struct Process *OurTask;
   struct Window  *old_pr_WindowPtr;
   char   *p;
   int    retval=1,
          ASL_Done = 0;

   /* If have asl.library, try requester */
   if(AslBase)
   {
      ASL_Done = 1;

      /* Allocate the file requester */
      if(!freq) freq = AllocAslRequest(ASL_FileRequest, NULL);

      if(freq)
      {
         if(AslRequestTags((APTR)freq,
            ASL_Hail,prompt,
            ASL_OKText,"Select",
            ASL_Window, Wind,
            ASL_Dir, fdir,
            TAG_DONE ))
         {
            strcpy(fdir,freq->rf_Dir);
            strcpy(fname,freq->rf_File);
         }
         else
         {
            retval=0;
         }
      }
      else
      {
         /* Failed to allocate file requester */
         ASL_Done = 0;
      }
      
   }
   
   if(!ASL_Done) /* Either no asl.library or couldn't allocate file requester */
   {
      OurTask = (struct Process *)FindTask(0L);
      old_pr_WindowPtr = (struct Window *)OurTask->pr_WindowPtr;
      OurTask->pr_WindowPtr = (APTR)Wind;

      if(!get_fname(Wind,Scr,prompt,fname,fdir))
      {
         retval=0;
      }

      OurTask->pr_WindowPtr = (APTR)old_pr_WindowPtr;
   }
   
   if(retval)  /* We got a filename bach from one of the file requesters */
   {
      p = stpcpy(fbuff,fdir);
      if( *(p-1) != ':')
      {
         *p = '/';
         p++;
      }
      p = stpcpy(p,fname);
   }

   return(retval);
}

/*------------------------------------------------------------------------*/


BOOL AslRequestTags(APTR request, ULONG tags, ...)
{
   return(AslRequest(request, (struct TagItem *)&tags));
}




