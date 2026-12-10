/* Shim <intuition/screens.h>: screens, screen types and SA_ tags.
 * NewScreen field order matches the NDK (main.c initialises it by
 * position). struct Screen must be complete: main.c declares one on the
 * stack for GetScreenData(). */
#ifndef INTUITION_SCREENS_H
#define INTUITION_SCREENS_H
#include <exec/types.h>
#include <graphics/gfx.h>
#include <graphics/rastport.h>
#include <graphics/text.h>
#include <graphics/view.h>
#include <utility/tagitem.h>

struct Gadget;
struct Window;
struct Layer;

struct NewScreen {
   WORD             LeftEdge, TopEdge, Width, Height, Depth;
   UBYTE            DetailPen, BlockPen;
   UWORD            ViewModes;      /* HIRES, INTERLACE, ... */
   UWORD            Type;           /* CUSTOMSCREEN, ... */
   struct TextAttr *Font;
   STRPTR           DefaultTitle;
   struct Gadget   *Gadgets;
   struct BitMap   *CustomBitMap;
};

struct Screen {
   struct Screen   *NextScreen;
   struct Window   *FirstWindow;
   WORD             LeftEdge, TopEdge;
   WORD             Width, Height;   /* MoG reads these from GetScreenData */
   WORD             MouseY, MouseX;
   UWORD            Flags;
   STRPTR           Title;
   STRPTR           DefaultTitle;
   BYTE             BarHeight, BarVBorder, BarHBorder, MenuVBorder,
                    MenuHBorder;
   BYTE             WBorTop, WBorLeft, WBorRight, WBorBottom;
   struct TextAttr *Font;
   struct ViewPort  ViewPort;        /* MoG uses &screen->ViewPort */
   struct RastPort  RastPort;
   struct BitMap    BitMap;
   /* struct Layer_Info LayerInfo omitted: private, unused by MoG */
   struct Gadget   *FirstGadget;
   UBYTE            DetailPen, BlockPen;
   UWORD            SaveColor0;
   struct Layer    *BarLayer;
   UBYTE           *ExtData;
   UBYTE           *UserData;
};

/* Screen types (NewScreen.Type, NewWindow.Type, GetScreenData type) */
#define SCREENTYPE     0x000F
#define WBENCHSCREEN   0x0001
#define PUBLICSCREEN   0x0002
#define CUSTOMSCREEN   0x000F
#define SHOWTITLE      0x0010
#define BEEPING        0x0020
#define CUSTOMBITMAP   0x0040
#define SCREENBEHIND   0x0080
#define SCREENQUIET    0x0100

/* Old name for the interlace view mode */
#define INTERLACE      LACE

/* PubScreenStatus() flags */
#define PSNF_PRIVATE   0x0001

/* SetPubScreenModes() modes (V36). current/handlers.c:201 sets SHANGHAI:
 * Workbench windows open on the default public screen. */
#define SHANGHAI       0x0001
/* Longest public screen name, without the NUL (V36) */
#define MAXPUBSCREENNAME 139
#define POPPUBSCREEN   0x0002

/* OpenScreenTags() / OpenScreenTagList() tags (V36) */
#define SA_Dummy       (TAG_USER + 32)
#define SA_Left        (SA_Dummy + 0x0001)
#define SA_Top         (SA_Dummy + 0x0002)
#define SA_Width       (SA_Dummy + 0x0003)
#define SA_Height      (SA_Dummy + 0x0004)
#define SA_Depth       (SA_Dummy + 0x0005)
#define SA_DetailPen   (SA_Dummy + 0x0006)
#define SA_BlockPen    (SA_Dummy + 0x0007)
#define SA_Title       (SA_Dummy + 0x0008)
#define SA_Colors      (SA_Dummy + 0x0009)
#define SA_ErrorCode   (SA_Dummy + 0x000A)
#define SA_Font        (SA_Dummy + 0x000B)
#define SA_SysFont     (SA_Dummy + 0x000C)
#define SA_Type        (SA_Dummy + 0x000D)
#define SA_BitMap      (SA_Dummy + 0x000E)
#define SA_PubName     (SA_Dummy + 0x000F)  /* data: STRPTR */
#define SA_PubSig      (SA_Dummy + 0x0010)
#define SA_PubTask     (SA_Dummy + 0x0011)
#define SA_DisplayID   (SA_Dummy + 0x0012)
#define SA_DClip       (SA_Dummy + 0x0013)
#define SA_Overscan    (SA_Dummy + 0x0014)
#define SA_ShowTitle   (SA_Dummy + 0x0016)
#define SA_Behind      (SA_Dummy + 0x0017)
#define SA_Quiet       (SA_Dummy + 0x0018)
#define SA_AutoScroll  (SA_Dummy + 0x0019)
#define SA_Pens        (SA_Dummy + 0x001A)  /* data: UWORD *, ~0-terminated */
#define SA_FullPalette (SA_Dummy + 0x001B)
#endif /* INTUITION_SCREENS_H */
