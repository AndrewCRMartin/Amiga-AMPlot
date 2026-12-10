/* Shim <libraries/asl.h>: asl.library's file requester (V36 names, and
 * the V38 ASLFR_ names for the same tags). Tag values are the NDK's.
 *
 * Only the file requester is provided; AllocAslRequest() returns NULL
 * for ASL_FontRequest and ASL_ScreenModeRequest. Pointer-valued tag
 * data is carried in ti_Data, which is pointer-sized here (see
 * utility/tagitem.h). */
#ifndef LIBRARIES_ASL_H
#define LIBRARIES_ASL_H
#include <exec/types.h>
#include <utility/tagitem.h>
#include <intuition/intuition.h>

#define AslName "asl.library"

/* Requester types */
#define ASL_FileRequest       0
#define ASL_FontRequest       1
#define ASL_ScreenModeRequest 2

struct FileRequester {
   APTR    rf_Reserved0;
   STRPTR  rf_File;            /* file name chosen (no path)            */
   STRPTR  rf_Dir;             /* drawer it is in                       */
   STRPTR  rf_Reserved1;
   UBYTE   rf_Reserved2;
   UBYTE   rf_Reserved3;
   APTR    rf_Reserved4;
   WORD    rf_LeftEdge, rf_TopEdge;    /* where the requester was last  */
   WORD    rf_Width, rf_Height;
   WORD    rf_Reserved5;
   LONG    rf_NumArgs;         /* multi-select: not supported, 0        */
   struct WBArg *rf_ArgList;
   APTR    rf_UserData;
   APTR    rf_Reserved6;
   APTR    rf_Reserved7;
   STRPTR  rf_Pat;             /* pattern gadget contents ("#?")         */
};
/* V38 names */
#define fr_File     rf_File
#define fr_Drawer   rf_Dir
#define fr_LeftEdge rf_LeftEdge
#define fr_TopEdge  rf_TopEdge
#define fr_Width    rf_Width
#define fr_Height   rf_Height
#define fr_NumArgs  rf_NumArgs
#define fr_ArgList  rf_ArgList
#define fr_UserData rf_UserData
#define fr_Pattern  rf_Pat

/* V36 tags */
#define ASL_TB          (TAG_USER + 0x80000)
#define ASL_Hail        (ASL_TB + 1)    /* STRPTR: window title          */
#define ASL_Window      (ASL_TB + 2)    /* struct Window *: parent       */
#define ASL_LeftEdge    (ASL_TB + 3)
#define ASL_TopEdge     (ASL_TB + 4)
#define ASL_Width       (ASL_TB + 5)
#define ASL_Height      (ASL_TB + 6)
#define ASL_HookFunc    (ASL_TB + 7)    /* accepted, never called        */
#define ASL_File        (ASL_TB + 8)    /* STRPTR: initial file name     */
#define ASL_Dir         (ASL_TB + 9)    /* STRPTR: initial drawer        */
#define ASL_FontName    (ASL_TB + 10)
#define ASL_Pattern     ASL_FontName    /* STRPTR: initial pattern       */
#define ASL_FontHeight  (ASL_TB + 11)
#define ASL_FontStyles  (ASL_TB + 12)
#define ASL_FontFlags   (ASL_TB + 13)
#define ASL_FrontPen    (ASL_TB + 14)
#define ASL_BackPen     (ASL_TB + 15)
#define ASL_MinHeight   (ASL_TB + 16)
#define ASL_MaxHeight   (ASL_TB + 17)
#define ASL_OKText      (ASL_TB + 18)   /* STRPTR: positive button       */
#define ASL_CancelText  (ASL_TB + 19)   /* STRPTR: negative button       */
#define ASL_FuncFlags   (ASL_TB + 20)   /* FILF_ flags                   */
#define ASL_ModeList    (ASL_TB + 21)
#define ASL_ExtFlags1   (ASL_TB + 22)   /* FIL1F_ flags                  */

/* ASL_FuncFlags */
#define FILF_DOWILDFUNC  128
#define FILF_DOMSGFUNC   64
#define FILF_SAVE        32     /* save requester: may name a new file    */
#define FILF_NEWIDCMP    16
#define FILF_MULTISELECT 8      /* not supported                          */
#define FILF_PATGAD      1      /* show a pattern gadget                  */
/* ASL_ExtFlags1 */
#define FIL1F_NOFILES    1      /* drawers only                           */
#define FIL1F_MATCHDIRS  2      /* pattern applies to drawers too         */

/* V38 names */
#define ASLFR_TitleText       ASL_Hail
#define ASLFR_Window          ASL_Window
#define ASLFR_InitialLeftEdge ASL_LeftEdge
#define ASLFR_InitialTopEdge  ASL_TopEdge
#define ASLFR_InitialWidth    ASL_Width
#define ASLFR_InitialHeight   ASL_Height
#define ASLFR_InitialFile     ASL_File
#define ASLFR_InitialDrawer   ASL_Dir
#define ASLFR_InitialPattern  ASL_Pattern
#define ASLFR_PositiveText    ASL_OKText
#define ASLFR_NegativeText    ASL_CancelText
#define ASLFR_Flags1          ASL_FuncFlags
#define ASLFR_Flags2          ASL_ExtFlags1
#define ASLFR_Screen          (ASL_TB + 40) /* struct Screen *            */
#define ASLFR_PubScreenName   (ASL_TB + 41) /* STRPTR                     */
#define ASLFR_PrivateIDCMP    (ASL_TB + 42)
#define ASLFR_SleepWindow     (ASL_TB + 43)
#define ASLFR_DoSaveMode      (ASL_TB + 44) /* BOOL: as FILF_SAVE         */
#define ASLFR_DoMultiSelect   (ASL_TB + 45)
#define ASLFR_DoPatterns      (ASL_TB + 46) /* BOOL: as FILF_PATGAD       */
#define ASLFR_DrawersOnly     (ASL_TB + 47) /* BOOL: as FIL1F_NOFILES     */
#define ASLFR_RejectIcons     (ASL_TB + 60) /* BOOL: hide *.info          */
#endif /* LIBRARIES_ASL_H */
