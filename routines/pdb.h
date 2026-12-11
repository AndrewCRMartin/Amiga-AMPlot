/***************************************************************************

   Program:    
   File:       pdb.h
   
   Version:    V1.7
   Date:       04.11.88
   Function:   Defines for PDB handling
   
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

****************************************************************************

   Usage:
   ======

****************************************************************************

   Revision History:
   =================
   V1.1  22.03.90       Added Secondary structure routines
   V1.2  28.03.90       Corrected field widths for V1.2 of ReadPDB
   V1.3  04.05.90       Added clear_pdb()
   V1.4  19.06.90       Changed SEC structure to correct chain and ins widths
   V1.5  19.07.90       Added INITINDEX macro
   V1.6  09.09.91       Added define so won't screw up if included twice
   V1.7  22.09.91       Altered character sizes for alignment
   11.12.26 Return types given in the prototypes (int where there was none)

***************************************************************************/
#ifndef _pdbdefs
#define _pdbdefs 1

#include <stdio.h>

struct pdb_entry
{
   char junk[8];
   int  atnum;
   char atnam[8];
   char resnam[8];
   int  resnum;
   char insert[8];
   char chain[8];
   double x,y,z,occ,bval;
   struct pdb_entry *next;
} ;

typedef struct pdb_entry PDB;

#define init_pdb(x) x = (PDB *)malloc(sizeof(PDB))

#define SELECT(x,w) x = (char *)malloc(5 * sizeof(char)); strcpy(x,w)

struct sec_entry
{
    char chain1[8];
    int  res1;
    char ins1[8];
    char chain2[8];
    int  res2;
    char ins2[8];
    char type;
    struct sec_entry *next;
} ;

typedef struct sec_entry SEC;

#define init_sec(x) x = (SEC *)malloc(sizeof(SEC))
#define clear_pdb(p) strcpy(p->junk,"      "); \
                     p->atnum=0; \
                     strcpy(p->atnam,"    "); \
                     strcpy(p->resnam,"    "); \
                     p->resnum=0; \
                     strcpy(p->insert," "); \
                     strcpy(p->chain," "); \
                     p->x = 0.0; p->y = 0.0; p->z = 0.0; \
                     p->occ = 0.0; p->bval = 0.0; \
                     p->next = NULL

#define init_index(z,y) z=(PDB **)malloc(((y)+1) * sizeof(PDB *))




int WritePDB(FILE *fp, PDB  *pdb);
int WritePDBRecord(FILE *fp, PDB  *pdb);


#endif
