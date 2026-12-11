#define VAX 1
/***************************************************************************

   Program:    
   File:       WritePDB.c
   
   Version:    V1.3
   Date:       08.03.89
   Function:   Write a PDB linked list
   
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
   This routine will write a .PDB file of any size from a linked list of 
   the protein structure. This list is contained in a linked set of 
   structures of type pdb_entry. The strucure is set up by including the 
   file "pdb.h". For details of the structure, see this file.

****************************************************************************

   Usage:
   ======
   WritePDB(fp, pdb)
   Input:   FILE  *fp      A pointer to the file to write
            PDB   *pdb     The start of the PDB linked list.

****************************************************************************

   Revision History:
   =================
   V1.2    28.03.90
   Modified to match the correct column definition of ReadPDB V1.2
   (N.B. There was no V1.1)
   
   V1.3     01.06.92
   Corrected header, to match standard. Autodoc'd, ANSIed. Added FPU check.
   11.12.26 Function definitions in ANSI style: return types given (int
            where there was none), parameters declared in the list

***************************************************************************/
#include <stdio.h>
#include <string.h>
#include <math.h>

#ifdef VAX
#include <stdlib.h>
#endif

#ifdef FPU
#include <m68881.h>
#endif

#include "pdb.h"

/**************************************************************************/
#define CR 13
#define LF 10

/**************************************************************************/
/*>WritePDB(FILE *fp, PDB *pdb)
   ----------------------------
   Write a PDB linked list by calls to WritePDBRecord()
   08.03.89 Original
   01.06.92 ANSIed and autodoc'd
*/
int WritePDB(FILE *fp,
             PDB  *pdb)
{
   PDB *p;

   for(p = pdb ; p ; p = p->next)
   {
      WritePDBRecord(fp,p);
   }
   return(0);
}

/**************************************************************************/
/*>WritePDB(FILE *fp, PDB *pdb)
   ----------------------------
   Write a PDB record
   08.03.89 Original
   28.03.90 Changed to match ReadPDB() V1.2 for column widths
   01.06.92 ANSIed and autodoc'd
*/
int WritePDBRecord(FILE *fp,
                   PDB  *pdb)
{
   fprintf(fp,"%6s%5d  %4s%4s%1s%4d%1s   %8.3lf%8.3lf%8.3lf%6.2lf%6.2lf\n",
           pdb->junk,
           pdb->atnum,
           pdb->atnam,
           pdb->resnam,
           pdb->chain,
           pdb->resnum,
           pdb->insert,
           pdb->x,
           pdb->y,
           pdb->z,
           pdb->occ,
           pdb->bval);
   return(0);
}
