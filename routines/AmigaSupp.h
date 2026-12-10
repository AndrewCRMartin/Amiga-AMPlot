#ifndef _AMIGASUPP_H
#define _AMIGASUPP_H

#include <exec/types.h>
#include "MyLib:font.h"

WBBorder(struct RastPort *rp,
         int x,
         int y,
         int xsize,
         int ysize)
;
WBDBorder(struct RastPort *rp,
          int x,
          int y,
          int xsize,
          int ysize)
;
DBorder3D(struct RastPort *rp,
          int x,
          int y,
          int xsize,
          int ysize,
          int tlpen,
          int brpen)
;
Border3D(struct RastPort *rp,
         int x,
         int y,
         int xsize,
         int ysize,
         int tlpen,
         int brpen)
;
CreateMessageWindow(struct Screen   *scrn,
                    char            *title,
                    char            *portname,
                    int             left,
                    int             top,
                    int             width,
                    int             height)
;
RemoveMessageWindow(void)
;
WriteMessage(char *text)
;
WriteMessageNR(char *text)
;
CreateKeyboardWindow(struct Screen   *scrn,
                     char            *title,
                     char            *portname,
                     int             left,
                     int             top,
                     int             width,
                     int             height)
;
RemoveKeyboardWindow(void)
;
ReadKybd(char  *prompt, 
         char  *text, 
         int   maxchar)
;
OnBoolGadget(struct Gadget    *gadg,
             struct Window    *wind,
             struct Requester *req)
;
WaitPointer(struct Window *window)
;
ClickPointerOld(struct Window *window)
;
ClearPointerV2(struct Window *window)
;
OnePointer(struct Window *window)
;
TwoPointer(struct Window *window)
;
ThreePointer(struct Window *window)
;
FourPointer(struct Window *window)
;
ClickPointer(struct Window *wind)
;
SafeRectFill(struct RastPort *rastport,
             int             x1,
             int             y1,
             int             x2,
             int             y2)
;
int STSAutoRequest(struct Window    *wind,
                   struct IntuiText *itext,
                   struct IntuiText *oktext,
                   struct IntuiText *canceltext,
                   ULONG            posflags,
                   ULONG            negflags,
                   int              xsize,
                   int              ysize)
;
CreateIText(struct IntuiText  *str,
            SHORT             left,
            SHORT             top,
            UBYTE             *mesg)
;
ReqMessage(struct Window *wind,
           char          *string,
           int           flag)
;
ReqMessage2(struct Window *wind,
            char          *string1,
            char          *string2,
            int           flag)
;
ReqMessage3(struct Window *wind,
            char          *string1,
            char          *string2,
            char          *string3,
            int           flag)
;
ReqMessage4(struct Window *wind,
            char          *string1,
            char          *string2,
            char          *string3,
            char          *string4,
            int           flag)
;
CheckExt(struct Window *wind,
         char          *string,
         char          *ext)
;
APTR WaitForReq(struct Window *Wind)
;
ClearWindow(struct Window *wind)
;
struct RastPort *InitDBuff(struct GfxBase *GfxBase,
          struct Screen  *screen,
          int            depth,
          struct Window  *window)
;
SetView1(void)
;
SetView2(void)
;
SwapView(struct Screen *scrn)
;
FreeDBuff(struct Screen    *screen,
          int              depth,
          struct RastPort  *rport2)
;
disptype(struct GfxBase *gbase,
         USHORT         *pal,
         USHORT         *GenLock)
;
SetUpFont(struct RastPort *RPort,
          char *fontname,
          int size);
struct TextFont *infontlist(LOADEDFONT *fontlist,
                            char *name,
                            int size);
char *CorrectPSCase(char *font);
Check(struct MenuItem *item)
;
Uncheck(struct MenuItem *item)
;
Select(struct Gadget *item)
;
Unselect(struct Gadget *item)
;
GetAFile(struct Library *AslBase,
         struct Window  *Wind,
         struct Screen  *Scr,
         char           *prompt,
         char           *fname,
         char           *fdir,
         char           *fbuff)
;
HandleMenu(USHORT firstcode,
           struct Menu *Menu1);
Make3D(APTR parent,
       int  requester,
       int  usepens,
       int  tlpen,
       int  brpen)
;
movewords(UWORD *in, unsigned char *out, ULONG WordsPerPlane);
ClipDraw(struct RastPort *rp, SHORT x0, SHORT y0, SHORT x1, SHORT y1, 
         SHORT left, SHORT up, SHORT right, SHORT down);


#endif