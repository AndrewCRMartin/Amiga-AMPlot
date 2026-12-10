/***************************************************************************

   Program:    STSLib
   File:       Die.c
   
   Version:    V1.3
   Date:       18.06.93
   Function:   Program death routine.
   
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
#include "sts_include.h"

void Cleanup(void);           /* V1.3 Added prototype                     */

/**************************************************************************/
/*>void Die(char *string)
   ----------------------
   Input:   char              *string  Character string.
   
   If IntuitionBase is available, displays string in an STSAutoRequester() and
   waits till the user clicks a gadget before calling the programmer supplied
   Cleanup() routine. Otherwise displays the message on stdout before calling
   Cleanup() and exiting

   12.03.92 V1.04 Fixed to call exit() not return().
   05.05.92 V1.08 Added check on string, so may be called with NULL.
*/
void Die(char *string)
{
   static int recursed = 0;  /* Stop Die() from recursing in ReqMessage() */
   char       *temp;
   
   if(!recursed && string != NULL)
   {
      recursed = 1;
      
      /* Try to issue a requester */
      if(IntuitionBase != NULL)
      {
         ReqMessage(NULL, string, 0);
      }
      else
      {
         printf("\n%s\n\n",string);
      }

      /* If we were *really* short of memory */
      if((temp = (char *)malloc(512)) == NULL)
         printf("\n%s\n\n",string);
      else
         free(temp);
   }

   if(!recursed)
   {
      recursed = 0;

      Cleanup();
   }
   exit(0);                      /* V1.04 */
}
