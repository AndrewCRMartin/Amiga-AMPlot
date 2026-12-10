/***************************************************************************

   Program:    STSLib
   File:       STSLib.h
   
   Version:    V1.2
   Date:       17.01.92
   Function:   STSLib main include file
   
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

   This program is copyright. Any copying without the permission of
   SciTech Software is illegal.

   Executables resulting from compiling with this code are freely
   distributable providing SciTech Software is acknowledged. Please see
   the manual for full distribution and copyright details.

****************************************************************************

   Description:
   ============

   STSLib is a library of routines to build 3D-look gadgets, window-based
   requesters and menus which correct their size to match the current 
   screen font. Compatible with both AmigaDOS V1.3 and V2.0

****************************************************************************

   Usage:
   ======

   This is the main include file which should be included by your code.
   It includes any required includes.

****************************************************************************

   Revision History:
   =================
   V1.2     14.05.92
   Modified release to include revisions V1.01-V1.08

***************************************************************************/
#ifndef _STSINCLUDE
#include <sts/GadgetLib.h>
#define _STSINCLUDE 1
#endif
