/***************************************************************************

   Program:    
   File:       Pointer.c 
   
   Version:    V1.4
   Date:       06.02.91
   Function:   Change the mouse pointer
   
   Copyright:  SciTech Software 1991
   Author:     Andrew C. R. Martin
   Address:    SciTech Software
               23, Stag Leys,
               Ashtead,
               Surrey,
               KT21 2TD.
   Phone:      +44 (0372) 275775
   EMail:      UUCP: cbmuk!cbmuka!scitec!amartin
               JANET: andrew@uk.ac.ox.biop
               
****************************************************************************

   This program is not in the public domain, but it may be freely copied
   and distributed for no charge providing this header is included.
   The code may be modified as required, but any modifications must be
   documented so that the person responsible can be identified. If someone
   else breaks this code, I don't want to be blamed for code that does not
   work! The code may not be sold commercially without prior permission from
   the author, although it may be given away free with commercial products,
   providing it is made clear that this program is free and that the source
   code is provided with the program.

****************************************************************************

   Description:
   ============
   Routines to change the mouse pointer to `WAIT' and `CLICK' and arrows
   with 1,2,3 or 4 next to them. Also a routine to give a V2.0 style
   ordinary pointer.

****************************************************************************

   Usage:
   ======
   WaitPointer(window)
   Input:   struct Window     *window     Pointer to a window structure

   ClickPointer(window)
   Input:   struct Window     *window     Pointer to a window structure

   ClickPointerOld(window)
   Input:   struct Window     *window     Pointer to a window structure

   ClearPointerV2(window)
   Input:   struct Window     *window     Pointer to a window structure

   OnePointer(window)
   Input:   struct Window     *window     Pointer to a window structure

   TwoPointer(window)
   Input:   struct Window     *window     Pointer to a window structure

   ThreePointer(window)
   Input:   struct Window     *window     Pointer to a window structure

   FourPointer(window)
   Input:   struct Window     *window     Pointer to a window structure

****************************************************************************

   Revision History:
   =================
   V1.1     01.03.91
   Added OnePointer(), TwoPointer(), ThreePointer(), FourPointer()

   V1.2     30.09.91
   Added ClearPointerV2()

   V1.3     28.05.92
   ANSIed and static'd
   
   V1.4     10.07.92
   Changed to new ClickPointer()

   10.12.26
   Linux: WaitPointer(), ClickPointer() and ClickPointerOld() use the
   desktop's own busy and crosshair pointers (SetHostPointer())
   11.12.26 Function definitions in ANSI style: return types given (int
            where there was none), parameters declared in the list

***************************************************************************/
#include <exec/types.h>
#include <intuition/intuition.h>
#include <proto/intuition.h>
#ifdef __linux__
#include <amiga_host.h>          /* SetHostPointer() (10.12.26)            */
#endif

/*------------------------------------------------------------------------*/
int WaitPointer(struct Window *window)
{
   static USHORT __chip Wait_data[] =
   {
      0,0,
      0x0000,0xFFFE,
      0x45BC,0x819E,
      0x4668,0x824A,
      0x4668,0x824A,
      0x57E8,0x83CA,
      0x5668,0x824A,
      0x3A68,0x824A,
      0x0000,0xFFFE,
      0,0
   };

#ifdef __linux__
   SetHostPointer(window, HOSTPOINTER_WAIT);  /* 10.12.26 the desktop's */
#else
   SetPointer(window,&Wait_data[0],8,15,-7,-4);
#endif
   return(0);
}

/*------------------------------------------------------------------------*/
int ClickPointerOld(struct Window *window)
{
   static USHORT __chip Click_data_old[] =
   {
      0,0,
      0x7000,0x0000,
      0x8800,0x0000,
      0x8000,0x0000,
      0x8000,0x0000,
      0x8000,0x0000,
      0x8800,0x0000,
      0x7000,0x0000, /* C */
      0x8000,0x8000,
      0x8000,0x8000,
      0x8000,0x8000,
      0x8000,0x8000,
      0x8000,0x8000,
      0x8000,0x8000,
      0xF800,0xF800, /* L */
      0xF800,0x0000,
      0x2000,0x0040,
      0x2000,0x0020,
      0x2000,0x07F0,
      0x2000,0x0020,
      0x2000,0x0040,
      0xF800,0x0000, /* I-> */
      0x7000,0x7000,
      0x8800,0x8800,
      0x8000,0x8000,
      0x8000,0x8000,
      0x8000,0x8000,
      0x8800,0x8800,
      0x7000,0x7000, /* C */
      0x8800,0x0000,
      0x9000,0x0000,
      0xA000,0x0000,
      0xC000,0x0000,
      0xA000,0x0000,
      0x9000,0x0000,
      0x8800,0x0000, /* K */
      0,0
   };

#ifdef __linux__
   SetHostPointer(window, HOSTPOINTER_CROSS); /* 10.12.26 the desktop's */
#else
   SetPointer(window,&Click_data_old[0],35,12,-12,-17);
#endif
   return(0);
}

/*------------------------------------------------------------------------*/
int ClearPointerV2(struct Window *window)
{
   static USHORT __chip Clear_data[] =
   {
      0,0,
      0xC000,0x4000,
      0x7000,0xB000,
      0x3C00,0x4C00,
      0x3F00,0x4300,
      0x1FC0,0x20C0,
      0x1FC0,0x2000,
      0x0F00,0x1100,
      0x0D80,0x1280,
      0x04C0,0x0940,
      0x0460,0x08A0,
      0x0020,0x0040,
      0,0
   };

   SetPointer(window,&Clear_data[0],11,14,-1,0);
   return(0);
}

/*------------------------------------------------------------------------*/
int OnePointer(struct Window *window)
{
   static USHORT __chip One_data[] =
   {
      0,0,
      0xC000,0x4000,
      0x7000,0xB000,
      0x3C00,0x4C00,
      0x3F00,0x4300,
      0x1FC0,0x20C0,
      0x1FC8,0x2000,
      0x0F18,0x1100,
      0x0D88,0x1280,
      0x04C8,0x0940,
      0x0448,0x0880,
      0x001C,0x0000,
      0,0
   };

   SetPointer(window,&One_data[0],11,14,-1,0);
   return(0);
}

/*------------------------------------------------------------------------*/
int TwoPointer(struct Window *window)
{
static USHORT __chip Two_data[] =
{
   0,0,
   0xC000,0x4000,
   0x7000,0xB000,
   0x3C00,0x4C00,
   0x3F00,0x4300,
   0x1FC0,0x20C0,
   0x1FCC,0x2000,
   0x0F12,0x1100,
   0x0D84,0x1280,
   0x04C8,0x0940,
   0x0450,0x0880,
   0x001E,0x0000,
   0,0
};

   SetPointer(window,&Two_data[0],11,15,-1,0);
   return(0);
}

/*------------------------------------------------------------------------*/
int ThreePointer(struct Window *window)
{
static USHORT __chip Three_data[] =
{
   0,0,
   0xC000,0x4000,
   0x7000,0xB000,
   0x3C00,0x4C00,
   0x3F00,0x4300,
   0x1FC0,0x20C0,
   0x1FCC,0x2000,
   0x0F12,0x1100,
   0x0D84,0x1280,
   0x04D2,0x0940,
   0x044C,0x0880,
   0,0
};

   SetPointer(window,&Three_data[0],10,15,-1,0);
   return(0);
}

/*------------------------------------------------------------------------*/
int FourPointer(struct Window *window)
{
static USHORT __chip Four_data[] =
{
   0,0,
   0xC000,0x4000,
   0x7000,0xB000,
   0x3C00,0x4C00,
   0x3F00,0x4300,
   0x1FC0,0x20C0,
   0x1FC2,0x2000,
   0x0F06,0x1100,
   0x0D8A,0x1280,
   0x04DF,0x0940,
   0x0442,0x0880,
   0x0002,0x0000,
   0,0
};

   SetPointer(window,&Four_data[0],11,16,-1,0);
   return(0);
}

/*------------------------------------------------------------------------*/
int ClickPointer(struct Window *wind)
{
static USHORT __chip Click_data[] =
{
   0,0,
   0xFFE0,0xFFE0,
   0xFFC0,0x8020,
   0xC040,0xA0A0,
   0xC040,0x9120,
   0xC040,0x8A20,
   0xC440,0x8020,
   0xC040,0x8A20,
   0xC040,0x9120,
   0xC040,0xA0A0,
   0xFFC0,0x8020,
   0x8000,0xFFE0,
   0,0
};

#ifdef __linux__
   SetHostPointer(wind, HOSTPOINTER_CROSS);   /* 10.12.26 the desktop's */
#else
   SetPointer(wind,&Click_data[0],11,16,-6,-5);
#endif
   return(0);
}
