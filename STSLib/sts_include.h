/***************************************************************************

   Program:    STSLib
   File:       STS_include.h
   
   Version:    V1.3
   Date:       18.06.93
   Function:   Includes and defines to recompile STSLib
   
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
   
>>>   NOTE:                                                              <<<
>>>   Assumes IntuitionBase has been opened and defined as an extern!    <<<

****************************************************************************

   Usage:
   ======

****************************************************************************

   Revision History:
   =================
   V1.0  19.11.91 Original
   V1.2  14.05.92 Modified release to include revisions V1.01-V1.08
   V1.3  18.06.93 Modifications for SAS/C V6.1

***************************************************************************/
/* System and C includes
*/
#include <exec/types.h>
#include <proto/all.h>
#include <intuition/intuitionbase.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

/**************************************************************************/
/* The normal STSLib include
*/
#include <sts/stslib.h>

/**************************************************************************/
/* If not defined, the V2.0 AutoRequest() will never be used by
   STSAutoRequest(). Comment this definition out if you always want to use
   the STS supplied requester.
*/
#define V2AUTOREQ 1
 
/**************************************************************************/
/* Externals which will be defined by the main program
*/
extern struct IntuitionBase *IntuitionBase;

/**************************************************************************/
/* Externals used by STSLib, defined when STS_MAIN is defined.
*/

#ifdef STS_MAIN
extern struct TextAttr STS_TOPAZ80 =
{
   (STRPTR)"topaz.font",
   TOPAZ_EIGHTY,0,0
};
#else /*------------------------------------------------------------------*/
extern struct TextAttr STS_TOPAZ80;
#endif



