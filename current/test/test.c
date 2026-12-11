#include <proto/all.h>
#include <exec/memory.h>
#include <math.h>
#include <string.h>
#include <stdlib.h>

static double        PSXMin = 0.0,  /* These are used for BoundingBox info */
                     PSXMax = 0.0,
                     PSYMin = 0.0,
                     PSYMax = 0.0;
struct IntuitionBase *IntuitionBase = NULL;
struct GfxBase       *GfxBase       = NULL;
struct DosBase       *DosBase       = NULL;
/***************************************************************************/
void Die(char *string)
{
   printf("%s\n",string);
   CloseLibraries();
   exit(0);
}

/***************************************************************************/
int main(void)
{
   OpenLibraries();

   PSXMin = 0.0;
   PSYMin = 0.0;
   PSXMax = 123.5;
   PSYMax = 127.2;
   
   PSFixBoundingBox(NULL, "test.ps");

   CloseLibraries();
   
   return(0);
}

/***************************************************************************/
/*>OpenLibraries(void)
   -------------------
   Open Amiga libraries.
   12.03.92 Original
   05.05.92 Added setting of OSVersion variable and font library
*/

#include <intuition/intuitionbase.h>

int OpenLibraries(void)
{
   if ((IntuitionBase=(struct IntuitionBase *)
               OpenLibrary("intuition.library",0)) == NULL)
               Die("Unable to open Intuition library");

   if ((GfxBase=(struct GfxBase *)
               OpenLibrary("graphics.library",0)) == NULL)
               Die("Unable to open Graphics library");

   if ((DosBase=(struct DosBase *)
               OpenLibrary("dos.library",0)) == NULL)
               Die("Unable to open Dos library");

   return(0);
}

/***************************************************************************/
int CloseLibraries(void)
{
   if(DosBase)
   {
      CloseLibrary(DosBase);
      DosBase = NULL;
   }
   if(GfxBase)
   {
      CloseLibrary(GfxBase);
      GfxBase = NULL;
   }
   if(IntuitionBase)
   {
      CloseLibrary((struct Library *)IntuitionBase);
      IntuitionBase = NULL;
   }
   return(0);
}

/***************************************************************************/
/*>PSFixBoundingBox(struct Window *wind, char *filename)
   -----------------------------------------------------
   Reads in an EPSF PostScript file, updates the BoundingBox information
   using the stored data and rewrites the file. The window information
   is simply used to post error messages.
   23.06.92 Original
*/
#include <dos/dos.h>
int PSFixBoundingBox(struct Window *wind,
                     char *filename)
{
   struct FileHandle *file = NULL;
   ULONG             filelen;
   UBYTE             *mem = NULL;
   

/*** Read the whole PostScript file into memory ***/
   if((file = (struct FileHandle *)Open(filename, MODE_OLDFILE)) == NULL)
   {
      ReqMessage3(wind,"Unable to open file",filename,"to update BoundingBox",0);
      goto Cleanup;
   }

   filelen = Seek((BPTR)file, Seek((BPTR)file, 0, OFFSET_END), OFFSET_BEGINNING);

   if((mem = (UBYTE *)AllocMem(filelen, MEMF_CLEAR)) == NULL)
   {
      ReqMessage2(wind,"Insufficient memory to","update BoundingBox",0);
      goto Cleanup;
   }

   if(Read((BPTR)file, (void *)mem, filelen) != filelen)
   {
      ReqMessage3(wind,"Error in reading",filename,"to update BoundingBox",0);
      goto Cleanup;
   }

   Close((BPTR)file);
   file = NULL;

/*** Modify the BoundingBox ***/
   FixBBox((char *)mem, (int)filelen);

/*** Write the fixed PostScript file ***/
   if((file = (struct FileHandle *)Open(filename, MODE_NEWFILE)) == NULL)
   {
      ReqMessage3(wind,"Unable to create file",filename,"to update BoundingBox",0);
      goto Cleanup;
   }

   if(Write((BPTR)file, (void *)mem, filelen) != filelen)
      ReqMessage3(wind,"Error in writing",filename,"to update BoundingBox",0);

Cleanup:
   if(file)   Close((BPTR)file);
   if(mem)    FreeMem(mem, filelen);
   
   return(0);
}

/***************************************************************************/
/*>FixBBox(char *script, int filelen)
   ----------------------------------
   Does the actual work of fixing the BoundingBox information.
   23.06.92 Original
*/
int FixBBox(char *script,
            int  filelen)
{
   char  *ptr,
         *ptr2,
         buffer[16],
         *bufp;
   int   xmin, xmax,
         ymin, ymax;
   
   /* Set mins and maxes from the globals */
   xmin = (int)floor(PSXMin);
   xmax = (int)ceil(PSXMax);
   ymin = (int)floor(PSYMin);
   ymax = (int)ceil(PSYMax);
   
   /* Search for the %%BoundingBox string */
   for(ptr = script; ptr < script+filelen-13; ptr++)
   {
      if(!strncmp(ptr, "%%BoundingBox", 13))
      {
         ptr += 13;
         /* Clear up to end of line */
         for(ptr2 = ptr; *ptr2 != '\n'; ptr2++) *ptr2 = ' ';
         
         /* Copy in the mins and maxes */
         ptr++;
         
         sprintf(buffer," %d",xmin);
         for(bufp = buffer; *bufp && ptr<ptr2; bufp++, ptr++) *ptr = *bufp;
         
         sprintf(buffer," %d",ymin);
         for(bufp = buffer; *bufp && ptr<ptr2; bufp++, ptr++) *ptr = *bufp;
         
         sprintf(buffer," %d",xmax);
         for(bufp = buffer; *bufp && ptr<ptr2; bufp++, ptr++) *ptr = *bufp;
         
         sprintf(buffer," %d",ymax);
         for(bufp = buffer; *bufp && ptr<ptr2; bufp++, ptr++) *ptr = *bufp;
         
         break;
      }
   }
   return(0);
}
