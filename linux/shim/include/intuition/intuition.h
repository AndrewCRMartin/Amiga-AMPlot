/*
 * Shim <intuition/intuition.h>: windows, gadgets, menus, requesters, text.
 *
 * FIELD ORDER MATCHES THE AMIGA NDK EXACTLY. current/interface.c (made by
 * PowerWindows) and current/gadgets.c fill these structs with positional
 * initialisers, so reordering any field silently corrupts them.
 *
 * One deliberate deviation: text fields that MoG initialises from string
 * literals (IntuiText.IText, Menu.MenuName, NewWindow.Title, ...) are
 * STRPTR (char *) instead of UBYTE * / BYTE *. Same size and position, but
 * no signedness warnings on hundreds of initialisers.
 */
#ifndef INTUITION_INTUITION_H
#define INTUITION_INTUITION_H

#include <exec/exec.h>
#include <graphics/gfx.h>
#include <graphics/clip.h>
#include <graphics/rastport.h>
#include <graphics/text.h>
#include <graphics/view.h>
#include <utility/tagitem.h>

struct Screen;
struct Window;

/* Default font sizes, from <intuition/preferences.h>: TextAttr.ta_YSize
 * for topaz.font in 80- and 60-column modes. */
#define TOPAZ_EIGHTY  8
#define TOPAZ_SIXTY   9

/* ===================================================================== */
/* Menus                                                                  */
/* ===================================================================== */
struct Menu {
   struct Menu     *NextMenu;
   WORD             LeftEdge, TopEdge;
   WORD             Width, Height;
   UWORD            Flags;
   STRPTR           MenuName;
   struct MenuItem *FirstItem;
   WORD             JazzX, JazzY, BeatX, BeatY;   /* Intuition-private */
};

/* Menu.Flags */
#define MENUENABLED  0x0001
#define MIDRAWN      0x0100

struct MenuItem {
   struct MenuItem *NextItem;
   WORD             LeftEdge, TopEdge;
   WORD             Width, Height;
   UWORD            Flags;
   LONG             MutualExclude;
   APTR             ItemFill;       /* IntuiText * or Image * */
   APTR             SelectFill;
   BYTE             Command;        /* Amiga-key shortcut */
   struct MenuItem *SubItem;
   UWORD            NextSelect;
};

/* MenuItem.Flags */
#define CHECKIT      0x0001
#define ITEMTEXT     0x0002
#define COMMSEQ      0x0004
#define MENUTOGGLE   0x0008
#define ITEMENABLED  0x0010
#define HIGHFLAGS    0x00C0
#define HIGHIMAGE    0x0000
#define HIGHCOMP     0x0040
#define HIGHBOX      0x0080
#define HIGHNONE     0x00C0
#define CHECKED      0x0100
#define ISDRAWN      0x1000
#define HIGHITEM     0x2000
#define MENUTOGGLED  0x4000

/* Packed menu numbers, as in current/menudefs.h and MENUPICK codes:
 * bits 0-4 menu, bits 5-10 item, bits 11-15 sub-item. */
#define MENUNULL     0xFFFF
#define NOMENU       0x001F
#define NOITEM       0x003F
#define NOSUB        0x001F
#define MENUNUM(n)   ((n) & 0x1F)
#define ITEMNUM(n)   (((n) >> 5) & 0x003F)
#define SUBNUM(n)    (((n) >> 11) & 0x001F)
#define SHIFTMENU(n) ((n) & 0x1F)
#define SHIFTITEM(n) (((n) & 0x3F) << 5)
#define SHIFTSUB(n)  (((n) & 0x1F) << 11)
#define FULLMENUNUM(menu,item,sub) \
        (SHIFTSUB(sub) | SHIFTITEM(item) | SHIFTMENU(menu))

/* ===================================================================== */
/* Text, borders, images                                                  */
/* ===================================================================== */
struct IntuiText {
   UBYTE             FrontPen, BackPen;
   UBYTE             DrawMode;
   WORD              LeftEdge;
   WORD              TopEdge;
   struct TextAttr  *ITextFont;
   STRPTR            IText;
   struct IntuiText *NextText;
};

/* Defaults for AutoRequest() texts */
#define AUTOFRONTPEN   0
#define AUTOBACKPEN    1
#define AUTODRAWMODE   JAM2
#define AUTOLEFTEDGE   6
#define AUTOTOPEDGE    3
#define AUTOITEXTFONT  NULL
#define AUTONEXTTEXT   NULL

struct Border {
   WORD           LeftEdge, TopEdge;
   UBYTE          FrontPen, BackPen;
   UBYTE          DrawMode;
   BYTE           Count;        /* number of XY pairs */
   WORD          *XY;           /* MoG declares these arrays as SHORT */
   struct Border *NextBorder;
};

struct Image {
   WORD          LeftEdge;
   WORD          TopEdge;
   WORD          Width;
   WORD          Height;
   WORD          Depth;
   UWORD        *ImageData;     /* planar data, Depth planes */
   UBYTE         PlanePick, PlaneOnOff;
   struct Image *NextImage;
};

/* ===================================================================== */
/* Gadgets                                                                */
/* ===================================================================== */
struct Gadget {
   struct Gadget    *NextGadget;
   WORD              LeftEdge, TopEdge;
   WORD              Width, Height;
   UWORD             Flags;
   UWORD             Activation;
   UWORD             GadgetType;
   APTR              GadgetRender;  /* Border * or Image * */
   APTR              SelectRender;
   struct IntuiText *GadgetText;
   LONG              MutualExclude;
   APTR              SpecialInfo;   /* StringInfo * or PropInfo * */
   UWORD             GadgetID;
   APTR              UserData;
};

/* Gadget.Flags */
#define GFLG_GADGHIGHBITS 0x0003
#define GADGHIGHBITS      0x0003
#define GADGHCOMP         0x0000
#define GADGHBOX          0x0001
#define GADGHIMAGE        0x0002
#define GADGHNONE         0x0003
#define GADGIMAGE         0x0004
#define GRELBOTTOM        0x0008
#define GRELRIGHT         0x0010
#define GRELWIDTH         0x0020
#define GRELHEIGHT        0x0040
#define SELECTED          0x0080
#define GADGDISABLED      0x0100
#define LABELIMAGE        0x2000

/* V36 (OS 2.0) names for Gadget.Flags, NDK values. The old names above
 * are the same bits. */
#define GFLG_GADGHCOMP    GADGHCOMP
#define GFLG_GADGHBOX     GADGHBOX
#define GFLG_GADGHIMAGE   GADGHIMAGE
#define GFLG_GADGHNONE    GADGHNONE
#define GFLG_GADGIMAGE    GADGIMAGE
#define GFLG_RELBOTTOM    GRELBOTTOM
#define GFLG_RELRIGHT     GRELRIGHT
#define GFLG_RELWIDTH     GRELWIDTH
#define GFLG_RELHEIGHT    GRELHEIGHT
#define GFLG_SELECTED     SELECTED
#define GFLG_DISABLED     GADGDISABLED
#define GFLG_TABCYCLE     0x0200
#define GFLG_STRINGEXTEND 0x0400
#define GFLG_IMAGEDISABLE 0x0800
#define GFLG_LABELMASK    0x3000
#define GFLG_LABELITEXT   0x0000
#define GFLG_LABELSTRING  0x1000
#define GFLG_LABELIMAGE   LABELIMAGE
#define GFLG_RELSPECIAL   0x4000
#define GFLG_EXTENDED     0x8000

/* Gadget.Activation */
#define RELVERIFY         0x0001
#define GADGIMMEDIATE     0x0002
#define ENDGADGET         0x0004
#define FOLLOWMOUSE       0x0008
#define RIGHTBORDER       0x0010
#define LEFTBORDER        0x0020
#define TOPBORDER         0x0040
#define BOTTOMBORDER      0x0080
#define TOGGLESELECT      0x0100
#define STRINGCENTER      0x0200
#define STRINGRIGHT       0x0400
#define LONGINT           0x0800
#define ALTKEYMAP         0x1000
#define BOOLEXTEND        0x2000
#define STRINGEXTEND      0x2000
#define ACTIVEGADGET      0x4000

/* V36 (OS 2.0) names for Gadget.Activation, NDK values */
#define GACT_RELVERIFY     RELVERIFY
#define GACT_IMMEDIATE     GADGIMMEDIATE
#define GACT_ENDGADGET     ENDGADGET
#define GACT_FOLLOWMOUSE   FOLLOWMOUSE
#define GACT_RIGHTBORDER   RIGHTBORDER
#define GACT_LEFTBORDER    LEFTBORDER
#define GACT_TOPBORDER     TOPBORDER
#define GACT_BOTTOMBORDER  BOTTOMBORDER
#define GACT_BORDERSNIFF   0x8000
#define GACT_TOGGLESELECT  TOGGLESELECT
#define GACT_BOOLEXTEND    BOOLEXTEND
#define GACT_STRINGLEFT    0x0000
#define GACT_STRINGCENTER  STRINGCENTER
#define GACT_STRINGRIGHT   STRINGRIGHT
#define GACT_LONGINT       LONGINT
#define GACT_ALTKEYMAP     ALTKEYMAP
#define GACT_STRINGEXTEND  STRINGEXTEND
#define GACT_ACTIVEGADGET  ACTIVEGADGET

/* Gadget.GadgetType */
#define GADGETTYPE        0xFC00
#define GTYP_GTYPEMASK    0x0007      /* BOOLGADGET, PROPGADGET, STRGADGET */
#define SYSGADGET         0x8000
#define SCRGADGET         0x4000
#define GZZGADGET         0x2000
#define REQGADGET         0x1000
#define BOOLGADGET        0x0001
#define GADGET0002        0x0002
#define PROPGADGET        0x0003
#define STRGADGET         0x0004

/* V36 (OS 2.0) names for Gadget.GadgetType, NDK values */
#define GTYP_GADGETTYPE   GADGETTYPE
#define GTYP_SYSGADGET    SYSGADGET
#define GTYP_SCRGADGET    SCRGADGET
#define GTYP_GZZGADGET    GZZGADGET
#define GTYP_REQGADGET    REQGADGET
#define GTYP_BOOLGADGET   BOOLGADGET
#define GTYP_GADGET0002   GADGET0002
#define GTYP_PROPGADGET   PROPGADGET
#define GTYP_STRGADGET    STRGADGET
#define GTYP_CUSTOMGADGET 0x0005
#define GTYP_SYSTYPEMASK  0x00F0
#define GTYP_SIZING       0x0010
#define GTYP_WDRAGGING    0x0020
#define GTYP_SDRAGGING    0x0030
#define GTYP_WDEPTH       0x0040
#define GTYP_SDEPTH       0x0050
#define GTYP_WZOOM        0x0060
#define GTYP_SUNUSED      0x0070
#define GTYP_CLOSE        0x0080
#define GTYP_WUPFRONT     GTYP_WDEPTH
#define GTYP_SUPFRONT     GTYP_SDEPTH
#define GTYP_WDOWNBACK    GTYP_WZOOM
#define GTYP_SDOWNBACK    GTYP_SUNUSED

struct StringExtend;    /* opaque (V36) */
struct KeyMap;          /* opaque */

struct StringInfo {
   UBYTE               *Buffer;      /* UBYTE * as in the NDK: MoG's */
   UBYTE               *UndoBuffer;  /* buffers are UBYTE arrays     */
   WORD                 BufferPos;
   WORD                 MaxChars;
   WORD                 DispPos;
   WORD                 UndoPos;
   WORD                 NumChars;
   WORD                 DispCount;
   WORD                 CLeft, CTop;
   struct StringExtend *Extension;
   LONG                 LongInt;     /* value when Activation has LONGINT */
   struct KeyMap       *AltKeyMap;
};

struct PropInfo {
   UWORD Flags;
   UWORD HorizPot;
   UWORD VertPot;
   UWORD HorizBody;
   UWORD VertBody;
   UWORD CWidth;
   UWORD CHeight;
   UWORD HPotRes, VPotRes;
   UWORD LeftBorder;
   UWORD TopBorder;
};

/* PropInfo.Flags */
#define AUTOKNOB     0x0001
#define FREEHORIZ    0x0002
#define FREEVERT     0x0004
#define PROPBORDERLESS 0x0008
#define KNOBHIT      0x0100
#define MAXBODY      0xFFFF
#define MAXPOT       0xFFFF

/* ===================================================================== */
/* Requesters                                                             */
/* ===================================================================== */
struct Requester {
   struct Requester *OlderRequest;
   WORD              LeftEdge, TopEdge;
   WORD              Width, Height;
   WORD              RelLeft, RelTop;
   struct Gadget    *ReqGadget;
   struct Border    *ReqBorder;
   struct IntuiText *ReqText;
   UWORD             Flags;
   UBYTE             BackFill;
   struct Layer     *ReqLayer;
   UBYTE             ReqPad1[32];
   struct BitMap    *ImageBMap;
   struct Window    *RWindow;
   struct Image     *ReqImage;
   UBYTE             ReqPad2[32];
};

/* Requester.Flags */
#define POINTREL     0x0001
#define PREDRAWN     0x0002
#define NOISYREQ     0x0004
#define SIMPLEREQ    0x0010
#define REQOFFWINDOW 0x1000
#define REQACTIVE    0x2000
#define SYSREQUEST   0x4000
#define DEFERREFRESH 0x8000

/* ===================================================================== */
/* Remember (AllocRemember)                                               */
/* ===================================================================== */
struct Remember {
   struct Remember *NextRemember;
   ULONG            RememberSize;
   UBYTE           *Memory;
};

/* ===================================================================== */
/* IDCMP messages                                                         */
/* ===================================================================== */
struct IntuiMessage {
   struct Message       ExecMessage;   /* first, so GetMsg() can return it */
   ULONG                Class;         /* one IDCMP flag */
   UWORD                Code;          /* e.g. SELECTDOWN, menu number */
   UWORD                Qualifier;
   APTR                 IAddress;      /* the Gadget * for GADGETUP/DOWN */
   WORD                 MouseX, MouseY;
   ULONG                Seconds, Micros;
   struct Window       *IDCMPWindow;
   struct IntuiMessage *SpecialLink;
};

/* IDCMP classes: NewWindow.IDCMPFlags and IntuiMessage.Class */
#define SIZEVERIFY      0x00000001L
#define NEWSIZE         0x00000002L
#define REFRESHWINDOW   0x00000004L
#define MOUSEBUTTONS    0x00000008L
#define MOUSEMOVE       0x00000010L
#define GADGETDOWN      0x00000020L
#define GADGETUP        0x00000040L
#define REQSET          0x00000080L
#define MENUPICK        0x00000100L
#define CLOSEWINDOW     0x00000200L
#define RAWKEY          0x00000400L
#define REQVERIFY       0x00000800L
#define REQCLEAR        0x00001000L
#define MENUVERIFY      0x00002000L
#define NEWPREFS        0x00004000L
#define DISKINSERTED    0x00008000L
#define DISKREMOVED     0x00010000L
#define WBENCHMESSAGE   0x00020000L
#define ACTIVEWINDOW    0x00040000L
#define INACTIVEWINDOW  0x00080000L
#define DELTAMOVE       0x00100000L
#define VANILLAKEY      0x00200000L
#define INTUITICKS      0x00400000L
#define LONELYMESSAGE   0x80000000L

/* V36 names for the same flags */
#define IDCMP_SIZEVERIFY      SIZEVERIFY
#define IDCMP_NEWSIZE         NEWSIZE
#define IDCMP_REFRESHWINDOW   REFRESHWINDOW
#define IDCMP_MOUSEBUTTONS    MOUSEBUTTONS
#define IDCMP_MOUSEMOVE       MOUSEMOVE
#define IDCMP_GADGETDOWN      GADGETDOWN
#define IDCMP_GADGETUP        GADGETUP
#define IDCMP_REQSET          REQSET
#define IDCMP_MENUPICK        MENUPICK
#define IDCMP_CLOSEWINDOW     CLOSEWINDOW
#define IDCMP_RAWKEY          RAWKEY
#define IDCMP_REQVERIFY       REQVERIFY
#define IDCMP_REQCLEAR        REQCLEAR
#define IDCMP_MENUVERIFY      MENUVERIFY
#define IDCMP_NEWPREFS        NEWPREFS
#define IDCMP_DISKINSERTED    DISKINSERTED
#define IDCMP_DISKREMOVED     DISKREMOVED
#define IDCMP_WBENCHMESSAGE   WBENCHMESSAGE
#define IDCMP_ACTIVEWINDOW    ACTIVEWINDOW
#define IDCMP_INACTIVEWINDOW  INACTIVEWINDOW
#define IDCMP_DELTAMOVE       DELTAMOVE
#define IDCMP_VANILLAKEY      VANILLAKEY
#define IDCMP_INTUITICKS      INTUITICKS
#define IDCMP_LONELYMESSAGE   LONELYMESSAGE

/* IntuiMessage.Code for MOUSEBUTTONS (from devices/inputevent.h) */
#define IECODE_LBUTTON  0x68
#define IECODE_RBUTTON  0x69
#define IECODE_UP_PREFIX 0x80
#define SELECTDOWN      (IECODE_LBUTTON)
#define SELECTUP        (IECODE_LBUTTON | IECODE_UP_PREFIX)
#define MENUDOWN        (IECODE_RBUTTON)
#define MENUUP          (IECODE_RBUTTON | IECODE_UP_PREFIX)

/* ===================================================================== */
/* Windows                                                                */
/* ===================================================================== */
struct NewWindow {
   WORD           LeftEdge, TopEdge;
   WORD           Width, Height;
   UBYTE          DetailPen, BlockPen;
   ULONG          IDCMPFlags;
   ULONG          Flags;
   struct Gadget *FirstGadget;
   struct Image  *CheckMark;
   STRPTR         Title;
   struct Screen *Screen;
   struct BitMap *BitMap;
   WORD           MinWidth, MinHeight;
   UWORD          MaxWidth, MaxHeight;
   UWORD          Type;          /* CUSTOMSCREEN, WBENCHSCREEN, ... */
};

struct Window {
   struct Window       *NextWindow;
   WORD                 LeftEdge, TopEdge;
   WORD                 Width, Height;
   WORD                 MouseY, MouseX;
   WORD                 MinWidth, MinHeight;
   UWORD                MaxWidth, MaxHeight;
   ULONG                Flags;
   struct Menu         *MenuStrip;
   STRPTR               Title;
   struct Requester    *FirstRequest;
   struct Requester    *DMRequest;
   WORD                 ReqCount;
   struct Screen       *WScreen;
   struct RastPort     *RPort;       /* MoG draws through this */
   BYTE                 BorderLeft, BorderTop, BorderRight, BorderBottom;
   struct RastPort     *BorderRPort;
   struct Gadget       *FirstGadget;
   struct Window       *Parent, *Descendant;
   UWORD               *Pointer;
   BYTE                 PtrHeight;
   BYTE                 PtrWidth;
   BYTE                 XOffset, YOffset;
   ULONG                IDCMPFlags;
   struct MsgPort      *UserPort;    /* IDCMP messages arrive here */
   struct MsgPort      *WindowPort;
   struct IntuiMessage *MessageKey;
   UBYTE                DetailPen, BlockPen;
   struct Image        *CheckMark;
   STRPTR               ScreenTitle;
   WORD                 GZZMouseX;
   WORD                 GZZMouseY;
   WORD                 GZZWidth;
   WORD                 GZZHeight;
   UBYTE               *ExtData;
   BYTE                *UserData;
   struct Layer        *WLayer;
   struct TextFont     *IFont;
   ULONG                MoreFlags;
};

/* Window.Flags / NewWindow.Flags */
#define WINDOWSIZING    0x00000001L
#define WINDOWDRAG      0x00000002L
#define WINDOWDEPTH     0x00000004L
#define WINDOWCLOSE     0x00000008L
#define SIZEBRIGHT      0x00000010L
#define SIZEBBOTTOM     0x00000020L
#define REFRESHBITS     0x000000C0L
#define SMART_REFRESH   0x00000000L
#define SIMPLE_REFRESH  0x00000040L
#define SUPER_BITMAP    0x00000080L
#define OTHER_REFRESH   0x000000C0L
#define BACKDROP        0x00000100L
#define REPORTMOUSE     0x00000200L
#define GIMMEZEROZERO   0x00000400L
#define BORDERLESS      0x00000800L
#define ACTIVATE        0x00001000L
#define WINDOWACTIVE    0x00002000L
#define INREQUEST       0x00004000L
#define MENUSTATE       0x00008000L
#define RMBTRAP         0x00010000L
#define NOCAREREFRESH   0x00020000L

/* V36 (OS 2.0) names for Window.Flags, NDK values */
#define WFLG_SIZEGADGET      WINDOWSIZING
#define WFLG_DRAGBAR         WINDOWDRAG
#define WFLG_DEPTHGADGET     WINDOWDEPTH
#define WFLG_CLOSEGADGET     WINDOWCLOSE
#define WFLG_SIZEBRIGHT      SIZEBRIGHT
#define WFLG_SIZEBBOTTOM     SIZEBBOTTOM
#define WFLG_REFRESHBITS     REFRESHBITS
#define WFLG_SMART_REFRESH   SMART_REFRESH
#define WFLG_SIMPLE_REFRESH  SIMPLE_REFRESH
#define WFLG_SUPER_BITMAP    SUPER_BITMAP
#define WFLG_OTHER_REFRESH   OTHER_REFRESH
#define WFLG_BACKDROP        BACKDROP
#define WFLG_REPORTMOUSE     REPORTMOUSE
#define WFLG_GIMMEZEROZERO   GIMMEZEROZERO
#define WFLG_BORDERLESS      BORDERLESS
#define WFLG_ACTIVATE        ACTIVATE
#define WFLG_WINDOWACTIVE    WINDOWACTIVE
#define WFLG_INREQUEST       INREQUEST
#define WFLG_MENUSTATE       MENUSTATE
#define WFLG_RMBTRAP         RMBTRAP
#define WFLG_NOCAREREFRESH   NOCAREREFRESH
#define WFLG_NW_EXTENDED     0x00040000L
#define WFLG_WINDOWREFRESH   0x01000000L
#define WFLG_WBENCHWINDOW    0x02000000L
#define WFLG_WINDOWTICKED    0x04000000L
#define WFLG_VISITOR         0x08000000L
#define WFLG_ZOOMED          0x10000000L
#define WFLG_HASZOOM         0x20000000L

/* Screens, screen types and SA_ tags */
#include <intuition/screens.h>

/* OpenWindowTags()/OpenWindowTagList() tags (NDK values) */
#define WA_Dummy (TAG_USER + 99)
#define WA_Left               (WA_Dummy + 0x01)
#define WA_Top                (WA_Dummy + 0x02)
#define WA_Width              (WA_Dummy + 0x03)
#define WA_Height             (WA_Dummy + 0x04)
#define WA_DetailPen          (WA_Dummy + 0x05)
#define WA_BlockPen           (WA_Dummy + 0x06)
#define WA_IDCMP              (WA_Dummy + 0x07)
#define WA_Flags              (WA_Dummy + 0x08)
#define WA_Gadgets            (WA_Dummy + 0x09)
#define WA_Checkmark          (WA_Dummy + 0x0A)
#define WA_Title              (WA_Dummy + 0x0B)
#define WA_ScreenTitle        (WA_Dummy + 0x0C)
#define WA_CustomScreen       (WA_Dummy + 0x0D)
#define WA_SuperBitMap        (WA_Dummy + 0x0E)
#define WA_MinWidth           (WA_Dummy + 0x0F)
#define WA_MinHeight          (WA_Dummy + 0x10)
#define WA_MaxWidth           (WA_Dummy + 0x11)
#define WA_MaxHeight          (WA_Dummy + 0x12)
#define WA_InnerWidth         (WA_Dummy + 0x13)
#define WA_InnerHeight        (WA_Dummy + 0x14)
#define WA_PubScreenName      (WA_Dummy + 0x15)
#define WA_PubScreen          (WA_Dummy + 0x16)
#define WA_PubScreenFallBack  (WA_Dummy + 0x17)
#define WA_WindowName         (WA_Dummy + 0x18)
#define WA_Colors             (WA_Dummy + 0x19)
#define WA_Zoom               (WA_Dummy + 0x1A)
#define WA_MouseQueue         (WA_Dummy + 0x1B)
#define WA_BackFill           (WA_Dummy + 0x1C)
#define WA_RptQueue           (WA_Dummy + 0x1D)
#define WA_SizeGadget         (WA_Dummy + 0x1E)
#define WA_DragBar            (WA_Dummy + 0x1F)
#define WA_DepthGadget        (WA_Dummy + 0x20)
#define WA_CloseGadget        (WA_Dummy + 0x21)
#define WA_Backdrop           (WA_Dummy + 0x22)
#define WA_ReportMouse        (WA_Dummy + 0x23)
#define WA_NoCareRefresh      (WA_Dummy + 0x24)
#define WA_Borderless         (WA_Dummy + 0x25)
#define WA_Activate           (WA_Dummy + 0x26)
#define WA_RMBTrap            (WA_Dummy + 0x27)
#define WA_WBenchWindow       (WA_Dummy + 0x28)
#define WA_SimpleRefresh      (WA_Dummy + 0x29)
#define WA_SmartRefresh       (WA_Dummy + 0x2A)
#define WA_SizeBRight         (WA_Dummy + 0x2B)
#define WA_SizeBBottom        (WA_Dummy + 0x2C)
#define WA_AutoAdjust         (WA_Dummy + 0x2D)
#define WA_GimmeZeroZero      (WA_Dummy + 0x2E)
#define WA_MenuHelp           (WA_Dummy + 0x2F)


/* Sizes Intuition uses (NDK) */
#define KNOBHMIN       6        /* minimum proportional knob size */
#define KNOBVMIN       4
#define CHECKWIDTH     19       /* checkmark width, hires */
#define COMMWIDTH      27       /* Amiga-key shortcut width, hires */
#define LOWCHECKWIDTH  13
#define LOWCOMMWIDTH   16

/* InputEvent qualifiers (IntuiMessage->Qualifier) */
#define IEQUALIFIER_LSHIFT    0x0001
#define IEQUALIFIER_RSHIFT    0x0002
#define IEQUALIFIER_CAPSLOCK  0x0004
#define IEQUALIFIER_CONTROL   0x0008
#define IEQUALIFIER_LALT      0x0010
#define IEQUALIFIER_RALT      0x0020
#define IEQUALIFIER_LCOMMAND  0x0040
#define IEQUALIFIER_RCOMMAND  0x0080
#define IEQUALIFIER_LEFTBUTTON  0x4000
#define IEQUALIFIER_RBUTTON     0x2000
#define IEQUALIFIER_RELATIVEMOUSE 0x8000
#endif /* INTUITION_INTUITION_H */
