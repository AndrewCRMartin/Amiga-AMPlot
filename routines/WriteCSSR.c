/***************************************************************************

   Program:    
   File:       WriteCSSR.c
   
   Version:    V1.1
   Date:       22.09.91
   Function:   Write a CSSR linked list
   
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

   WriteCSSR(fp,cssr,name,title)
   -----------------------------
   This subroutine will write a CSSR file from a linked list of structures 
   of type cssr_entry. 
   The strucure is set up by including the file "cssr.h". For details of 
   the structure, see this file.

****************************************************************************

   Usage:
   ======
   WriteCSSR(fp,cssr,name,title)
   Input:   FILE     *fp      A pointer to type FILE in which the
                              CSSR file is stored.
            CSSR     *cssr    A pointer to the first allocated item of
                              the CSSR linked list
            char     *name    The molecule's name.
            char     *title   Title on the molecule.

****************************************************************************

   Revision History:
   =================
   V1.1     01.06.92
   Autodoc'd. Added FPU check.
   11.12.26 Function definitions in ANSI style: return types given (int
            where there was none), parameters declared in the list
   
***************************************************************************/
#include <stdio.h>
#include <string.h>
#include <math.h>

#ifdef FPU
#include <m68881.h>
#endif

#ifdef VAX
#include <stdlib.h>
#endif

/* Note cssr includes pdb */
#include "cssr.h"

#include "mylib:macros.h"

#define CR 13
#define LF 10

/**************************************************************************/
/*>WriteCSSR(FILE *fp, CSSR *cssr, char *name, char *title)
   --------------------------------------------------------
   Input:   FILE     *fp      A pointer to type FILE in which the
                              CSSR file is stored.
            CSSR     *cssr    A pointer to the first allocated item of
                              the CSSR linked list
            char     *name    The molecule's name.
            char     *title   Title on the molecule.

   Write a CSSR file from a CSSR linked list.

   22.09.91 Original
   01.06.92 Autodoc'd
*/
int WriteCSSR(FILE  *fp,
              CSSR  *cssr,
              char  *name,
              char  *title)
{
   double cell[3],
         alpha, beta, gamma;
   int   natom;
   CSSR  *p;
   
   /* Initilialise cell parameters */
   cell[0] = cell[1] = cell[2] = 1.0;
   alpha = beta = gamma = 90.0;
   
   /*** Record 1, assume no REFCODE ***/
   fprintf(fp,"                                      %8.3lf%8.3lf%8.3lf\n",
           cell[0],cell[1],cell[2]);
   
   /*** Record 2 ***/
   fprintf(fp,"                     %8.3lf%8.3lf%8.3lf\n",alpha,beta,gamma);

   /*** Record 3 ***/
   /* Assume orthogonal */
   /* Count the atoms   */
   for(p=cssr, natom=0; p; NEXT(p)) natom++;
   fprintf(fp,"%4d   1 %-60s\n",natom,name);
   
   /*** Record 4 ***/
   /* We'll assume the charges are valid (even if 0.0) */
   fprintf(fp,"     2 %-60s\n",title);
   
   /*** Remaining records represent the atoms... ***/
   for(p=cssr; p; NEXT(p))
   {
      fprintf(fp,"%4d %-4s  %9.5lf %9.5lf %9.5lf %4d%4d%4d%4d%4d%4d%4d%4d %8.4lf %2d\n",
              p->atnum,
              p->atnam,
              p->x,
              p->y,
              p->z,
              p->link[0],
              p->link[1],
              p->link[2],
              p->link[3],
              p->link[4],
              p->link[5],
              p->link[6],
              p->link[7],
              p->charge,
              p->group);
   }
   
   return(0);
}

