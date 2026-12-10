/* Shim <clib/intuition_protos.h>: intuition.library functions used by
 * MoG, Build, Convert, UnConvert, ColWindow and MakeMoG. */
#ifndef CLIB_INTUITION_PROTOS_H
#define CLIB_INTUITION_PROTOS_H
#include <intuition/intuition.h>

/* Screens */
struct Screen *OpenScreen(struct NewScreen *newScreen);
struct Screen *OpenScreenTags(struct NewScreen *newScreen, ULONG tag1Type,
                              ...);   /* tags: ULONG; data: pointer-sized */
struct Screen *OpenScreenTagList(struct NewScreen *newScreen,
                                 struct TagItem *tagList);
BOOL           CloseScreen(struct Screen *screen);
UWORD          PubScreenStatus(struct Screen *screen, ULONG statusFlags);
struct Screen *LockPubScreen(CONST_STRPTR name);
void           UnlockPubScreen(CONST_STRPTR name, struct Screen *screen);
BOOL           GetScreenData(APTR buffer, ULONG size, ULONG type,
                             struct Screen *screen);
void           ShowTitle(struct Screen *screen, BOOL showIt);
void           ScreenToBack(struct Screen *screen);
void           ScreenToFront(struct Screen *screen);
LONG           RemakeDisplay(void);
LONG           MakeScreen(struct Screen *screen);
BOOL           WBenchToBack(void);
BOOL           WBenchToFront(void);

/* Windows */
struct Window *OpenWindow(struct NewWindow *newWindow);
struct Window *OpenWindowTagList(struct NewWindow *newWindow,
                                 struct TagItem *tagList);
struct Window *OpenWindowTags(struct NewWindow *newWindow, ULONG tag1Type,
                              ...);   /* tags: ULONG; data: pointer-sized */
void           CloseWindow(struct Window *window);
void           ActivateWindow(struct Window *window);
/* Changes the IDCMP classes; creates the UserPort if there is none and
 * deletes it (if Intuition made it) when the classes become 0. */
BOOL           ModifyIDCMP(struct Window *window, ULONG flags);
/* Mouse pointer: sprite data is 2 UWORDs per row (+ 2 header/trailer
 * pairs), as in routines/pointer.c. */
void           SetPointer(struct Window *window, UWORD *pointer,
                          LONG height, LONG width, LONG xOffset,
                          LONG yOffset);
void           ClearPointer(struct Window *window);

/* Menus */
BOOL             SetMenuStrip(struct Window *window, struct Menu *menu);
void             ClearMenuStrip(struct Window *window);
void             OnMenu(struct Window *window, UWORD menuNumber);
void             OffMenu(struct Window *window, UWORD menuNumber);
struct MenuItem *ItemAddress(struct Menu *menuStrip, UWORD menuNumber);

/* Gadgets */
UWORD AddGList(struct Window *window, struct Gadget *gadget, UWORD position,
               WORD numGad, struct Requester *requester);
UWORD RemoveGList(struct Window *remPtr, struct Gadget *gadget,
                  WORD numGad);
UWORD AddGadget(struct Window *window, struct Gadget *gadget, ULONG position);
UWORD RemoveGadget(struct Window *window, struct Gadget *gadget);
void  RefreshGadgets(struct Gadget *gadgets, struct Window *window,
                     struct Requester *requester);
void  RefreshGList(struct Gadget *gadgets, struct Window *window,
                   struct Requester *requester, LONG numGad);
void  OnGadget(struct Gadget *gadget, struct Window *window,
               struct Requester *requester);
void  OffGadget(struct Gadget *gadget, struct Window *window,
                struct Requester *requester);
BOOL  ActivateGadget(struct Gadget *gadgets, struct Window *window,
                     struct Requester *requester);
void  ModifyProp(struct Gadget *gadget, struct Window *window,
                 struct Requester *requester, ULONG flags, ULONG horizPot,
                 ULONG vertPot, ULONG horizBody, ULONG vertBody);
void  NewModifyProp(struct Gadget *gadget, struct Window *window,
                    struct Requester *requester, ULONG flags,
                    ULONG horizPot, ULONG vertPot, ULONG horizBody,
                    ULONG vertBody, LONG numGad);
/* TRUE if the two times are within the double-click interval (0.5 s) */
BOOL  DoubleClick(ULONG sSeconds, ULONG sMicros, ULONG cSeconds,
                  ULONG cMicros);
void  CurrentTime(ULONG *seconds, ULONG *micros);

/* Requesters and text */
BOOL Request(struct Requester *requester, struct Window *window);
void EndRequest(struct Requester *requester, struct Window *window);
BOOL AutoRequest(struct Window *window, struct IntuiText *body,
                 struct IntuiText *posText, struct IntuiText *negText,
                 ULONG pFlag, ULONG nFlag, ULONG width, ULONG height);
void PrintIText(struct RastPort *rp, struct IntuiText *iText,
                LONG left, LONG top);
LONG IntuiTextLength(struct IntuiText *iText);
void DrawBorder(struct RastPort *rp, struct Border *border,
                LONG leftOffset, LONG topOffset);

/* Memory */
APTR AllocRemember(struct Remember **rememberKey, ULONG size, ULONG flags);
void FreeRemember(struct Remember **rememberKey, BOOL reallyForget);

/* Declared so every call in the original sources has a prototype; not
 * yet implemented by the shim. */
/* Public screens (V36; current/handlers.c) */
void  GetDefaultPubScreen(STRPTR nameBuffer);
void  SetDefaultPubScreen(STRPTR name);
UWORD SetPubScreenModes(ULONG modes);
/* Window depth (current/messages.c, routines/messages.c) */
void  WindowToFront(struct Window *window);
void  WindowToBack(struct Window *window);
/* Window size (current/main.c, Linux) */
void  SizeWindow(struct Window *window, LONG dx, LONG dy);
void  ChangeWindowBox(struct Window *window, LONG left, LONG top,
                      LONG width, LONG height);
BOOL  WindowLimits(struct Window *window, LONG widthMin, LONG heightMin,
                   ULONG widthMax, ULONG heightMax);
/* Requesters (STSLib/Windows.c) */
void  InitRequester(struct Requester *requester);
#endif
