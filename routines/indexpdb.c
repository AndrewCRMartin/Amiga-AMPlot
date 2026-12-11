/***************************************************************************

   Program:    
   File:       IndexPDB.c
   
   Version:    V1.1
   Date:       19.07.90
   Function:   Make an index array for a PDB linked list
   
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
               
   Written:    While at Laboratory of Mathematical Biology
                        National Institute for Medical Research,
                        The Ridgeway,
                        Mill Hill,
                        London,
                        NW7 1AA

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
   IndexPDB() creates an array of pointers to each PDB record in a linked
   list. This allows random access to atoms without having to step through
   the PDB linked list.
   The calling code must define indx as:    PDB **indx;
   and allocate space for the index with:   init_index(indx,natoms);
   
   pdb.h must be included before using this routine.

****************************************************************************

   Usage:
   ======
   IndexPDB(pdb,natom,indx)
   Input:    PDB   *pdb        Pointer to the start of a PDB linked list.
             int   natom       Number of atoms in the PDB linked list.
   Output:   PDB   **indx      An array of pointers to the PDB records.

   pdb.h must be included before using this routine.

****************************************************************************

   Revision History:
   =================
   V1.0.1   15.02.91
   Corrected comments to match new standard.
   
   V1.1     01.06.92
   ANSIed and documented, FPU condition added
   11.12.26 Function definitions in ANSI style: return types given (int
            where there was none), parameters declared in the list

****************************************************************************/
#include "mylib:pdb.h"
#include "mylib:macros.h"
#include <math.h>

#ifdef FPU
#include <m68881.h>
#endif

/***************************************************************************/
/*>IndexPDB(PDB *pdb, PDB **indx)
   ------------------------------
   Input:    PDB   *pdb        Pointer to the start of a PDB linked list.
             int   natom       Number of atoms in the PDB linked list.
   Output:   PDB   **indx      An array of pointers to the PDB records.
   pdb.h must be included before using this routine.
   19.07.90 Original
   01.06.92 ANSIed and documented.
*/
int IndexPDB(PDB *pdb, PDB **indx)
{
   PDB *p;
   int i=0;

   for(p=pdb;p;NEXT(p))
      indx[i++] = p;
      
   return(0);
}

/*************************** Demonstration Code *****************************/
#ifdef DEMO
#include <stdio.h>
int main(int argc, char **argv)
{
   FILE *fp;
   int  natom;
   PDB  *pdb,**indx,*p;

   /* Process the command line */
   if(argc==1)
   {
      printf("Usage: indexpdb <filename.pdb>\n");
      exit(1);
   }
   argv++;

   /* Initialise the PDB list */
   init_pdb(pdb);

   /* Open and read in the PDB file */
   if((fp=fopen(argv[0],"r"))==NULL)
   {
      printf("Unable to open file %s\n",argv[0]);
      exit(1);
   }
   ReadPDB(fp,pdb,&natom);

   /* Initialise the index */
   init_index(indx,natom);

   /* Index the PDB list */
   IndexPDB(pdb,natom,indx);

   /* Now print out some atoms at random */
   printf("Atom 10:\n");
   p=indx[9];
   WritePDBRecord(stdout,p);   
   printf("Atom 20:\n");
   p=indx[19];
   WritePDBRecord(stdout,p);   
   printf("Atom 30:\n");
   p=indx[29];
   WritePDBRecord(stdout,p);   
   printf("Atom 40:\n");
   p=indx[39];
   WritePDBRecord(stdout,p);   
   printf("Atom 50:\n");
   p=indx[49];
   WritePDBRecord(stdout,p);   
}
#endif
