/****************************************************************************

   Program:    AMPlot V2.0
   File:       prototypes.h
   
   Version:    V0.1
   Date:       13.03.92
   Function:   Amiga system and C includes
   
   Copyright:  SciTech Software 1992
   Author:     Dr. Andrew C. R. Martin
   Address:    SciTech Software
               23, Stag Leys,
               Ashtead,
               Surrey,
               KT21 2TD.
   Phone:      +44 (0372) 275775
   EMail:      UUCP: cbmuk!cbmuka!scitec!amartin
               JANET: andrew@uk.ac.ox.biop
               
*****************************************************************************

   This program is copyright. Any copying without the permission of
   SciTech Software is illegal.

*****************************************************************************

   Description:
   ============
   Includes prototype files.

*****************************************************************************

   Usage:
   ======

*****************************************************************************

   Revision History:
   =================

****************************************************************************/

#ifndef DOPROTOS

#include "main_protos.h"
#include "handlers_protos.h"
#include "menus_protos.h"
#include "requesters_protos.h"
#include "FileIO_protos.h"
#include "Plots_protos.h"
#include "axes_protos.h"
#include "commands_protos.h"
#include "fonts_protos.h"
#include "plotting_protos.h"
#include "svdfit_protos.h"
#include "smooth_protos.h"
#include "robust_protos.h"
#include "rexx_protos.h"
#include "barchart_protos.h"
#include "piechart_protos.h"
#include "hpgl_protos.h"
#include "messages_protos.h"
#include "dr2d_protos.h"

/* 10.12.26 ACRM: routines from my Amiga library called by AMPlot. Declared
   here, not by including mylib:AmigaSupp.h, whose font routines clash with
   AMPlot's own (LOADEDFONT, CorrectPSCase(), infontlist(), HandleMenu()).
*/
int Check(struct MenuItem *item);              /* gadgmenu.c          */
int Uncheck(struct MenuItem *item);
int Select(struct Gadget *item);
int Unselect(struct Gadget *item);
int WaitPointer(struct Window *window);        /* pointer.c           */
int ClickPointer(struct Window *wind);
int GetAFile(struct Library *AslBase, struct Window *Wind,
             struct Screen *Scr, char *prompt, char *fname, char *fdir,
             char *fbuff);                     /* GetAFile.c          */
#ifdef __linux__
int GetAFilePattern(struct Library *AslBase, struct Window *Wind,
                    struct Screen *Scr, char *prompt, char *fname,
                    char *fdir, char *fbuff,
                    char *pattern);            /* GetAFile.c (11.12.26) */
#endif
int SafeRectFill(struct RastPort *rastport, int x1, int y1,
                 int x2, int y2);              /* saferectfill.c      */
int ReqMessage2(struct Window *wind, char *string1, char *string2,
                int flag);                     /* text.c              */
int ReqMessage3(struct Window *wind, char *string1, char *string2,
                char *string3, int flag);
#endif /* DOPROTOS */
