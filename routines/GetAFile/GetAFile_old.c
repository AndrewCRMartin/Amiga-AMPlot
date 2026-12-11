#include <exec/types.h>
#include <intuition/intuition.h>
#include <libraries/dosextens.h>
#include <string.h>

int GetAFile(struct Window *Wind,
             struct Screen *Scr,
             char *prompt,
             char *fname,
             char *fdir,
             char *fbuff)
/* ACRM 02.04.89
   This is an interface routine to Charlie Heath's filename requester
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
{
   struct Process *OurTask;
   struct Window  *old_pr_WindowPtr;
   char   *p;
   int    retval=1;


   OurTask = (struct Process *)FindTask(0L);
   old_pr_WindowPtr = (struct Window *)OurTask->pr_WindowPtr;
   OurTask->pr_WindowPtr = (APTR)Wind;

   if(!get_fname(Wind,Scr,prompt,fname,fdir))
   {
      retval=0;
   }

   OurTask->pr_WindowPtr = (APTR)old_pr_WindowPtr;

   p = stpcpy(fbuff,fdir);
   if( *(p-1) != ':')
   {
      *p = '/';
      p++;
   }
   p = stpcpy(p,fname);

   return(retval);
}
