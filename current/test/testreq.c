#include <exec/types.h>
#include <intuition/intuition.h>
#include <sts/stslib.h>

/**************************************************************************/
#define NUMBUFF      8
#define MAXBUFF      160

struct NewWindow     *nw;
struct Window        *ReqWind;
struct IntuitionBase *IntuitionBase;
struct GfxBase       *GfxBase;

struct Gadget        *PieLabelsOK,
                     *PieLabelsKillAll,
                     *PieLabPrev,
                     *PieLabNext,
                     *PieLabKill,
                     *PieLabText,
                     *PieLabAngle,
                     *PieLabDist;
UBYTE                PieLabTextBuff[MAXBUFF],
                     PieLabFontBuff[MAXBUFF],
                     PieLabSizeBuff[NUMBUFF],
                     PieLabAngleBuff[NUMBUFF],
                     PieLabDistBuff[NUMBUFF];
int                  tlpen = 2,
                     brpen = 1;

/**************************************************************************/
/*>struct NewWindow *BuildPieLabReq(struct Screen *scrn)
   -----------------------------------------------------
   Builds the equivalent of the Extra labels requester for Pie charts
   16.06.92 Original
*/
struct NewWindow *BuildPieReq(struct Screen *scrn)
{
   struct NewWindow *nw;
   nw = BuildWindow(scrn,10,10,365,160," Extra Pie Labels",0,0);
   
   PieLabelsOK      = BuildBoolGadget(nw,"OK",      -1,-1,8,1,1,tlpen,brpen,0,0);
   PieLabelsKillAll = BuildBoolGadget(nw,"Kill All",-2,-1,8,1,1,tlpen,brpen,0,0);
   MakeEndGadget(PieLabelsOK);
   MakeEndGadget(PieLabelsKillAll);

   PieLabPrev = BuildBoolGadget(nw,"Prev", 129,100,0,1,0,0,0,0,0);
   PieLabNext = BuildBoolGadget(nw,"Next", 182,100,0,1,0,0,0,0,0);
   PieLabKill = BuildBoolGadget(nw,"Kill", 157,116,0,1,0,0,0,0,0);
   BuildFrame(nw,122,93,120,44,0,0,1);

   PieLabText =
   BuildStringGadget(nw,PieLabTextBuff,MAXBUFF, 60, 20,35,tlpen,brpen,2,0);
   BuildStringGadget(nw,PieLabFontBuff,MAXBUFF, 60, 40,20,tlpen,brpen,2,0);
   BuildStringGadget(nw,PieLabSizeBuff,NUMBUFF,276, 40, 8,tlpen,brpen,2,0);
   BuildText(nw,"Text", 1, 60,20,1);
   BuildText(nw,"Font", 1, 60,40,1);
   BuildText(nw,"Size", 1,276,40,1);
   
   PieLabAngle =
   BuildStringGadget(nw,PieLabAngleBuff,NUMBUFF, 60, 60, 8,tlpen,brpen,2,0);
   PieLabDist =
   BuildStringGadget(nw,PieLabDistBuff,NUMBUFF,276, 60, 8,tlpen,brpen,2,0);
   BuildText(nw,"Angle",    1, 60,60,1);
   BuildText(nw,"Distance", 1,276,60,1);

   return(nw);
}

/**************************************************************************/
int main(void)
{
   OpenLibraries();
   
   nw = BuildPieReq(NULL);
   ReqWind = (struct Window *)OpenWindow(nw);
   
   Delay(250);
   
   Cleanup();
}

/**************************************************************************/
int Cleanup(void)
{
   if(ReqWind) CloseWindow(ReqWind);

   if(GfxBase)
   {
      CloseLibrary(GfxBase);
      GfxBase = NULL;
   }
   if(IntuitionBase)
   {
      CloseLibrary(IntuitionBase);
      IntuitionBase = NULL;
   }
   return(0);
}
   
/**************************************************************************/
int OpenLibraries(void)
{
   if ((IntuitionBase=(struct IntuitionBase *)
               OpenLibrary("intuition.library",31)) == NULL)
               Die("Unable to open Intuition library");

   if ((GfxBase=(struct GfxBase *)
               OpenLibrary("graphics.library",31)) == NULL)
               Die("Unable to open Graphics library");

   return(0);
}
