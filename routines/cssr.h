/***************************************************************************

   Program:    
   File:       cssr.h
   
   Version:    V1.0
   Date:       09.09.91
   Function:   Defines for CSSR handling
   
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
   Structure definitions for ReadCSSR()

****************************************************************************

   Usage:
   ======

****************************************************************************

   Revision History:
   =================
   11.12.26 Return types given in the prototypes (int where there was none)

***************************************************************************/
#include "mylib:pdb.h"

struct cssr_entry
{
   int   atnum;
   char  atnam[8];
   int   group;
   int   link[8];
   double charge;
   double x,y,z;
   struct cssr_entry *next;
} ;

typedef struct cssr_entry CSSR;

#define init_cssr(x) x = (CSSR *)malloc(sizeof(CSSR))

#define clear_cssr(p) p->atnum=0; \
                      strcpy(p->atnam,"    "); \
                      p->group=0; \
                      p->x = 0.0; p->y = 0.0; p->z = 0.0; \
                      p->charge = 0.0; \
                      p->link[0] = p->link[1] = p->link[2] = p->link[3] = 0; \
                      p->link[4] = p->link[5] = p->link[6] = p->link[7] = 0; \
                      p->next = NULL

/**************************************************************************/
/* Prototypes
*/
int ReadCSSR(FILE  *fp,
             CSSR  *cssr,
             int   *natom,
             char  *name,
             char  *title);
int ReadCSSRasPDB(FILE  *fp,
                  PDB   *pdb,
                  int   *natom);
int NormaliseCSSR(CSSR *cssr,
                  double cell[3],
                  double alpha,
                  double beta,
                  double gamma);
int NormalisePDB(PDB   *pdb,
                 double cell[3],
                 double alpha,
                 double beta,
                 double gamma);
int ortho(double cell[3],
          double alpha,
          double beta,
          double gamma,
          double amatrx[3][3],
          int   isw,
          int   ncode);
int invert33(double s[3][3],
             double ss[3][3]);
int WriteCSSR(FILE *fp,
              CSSR *cssr,
              char *name,
              char *title);
