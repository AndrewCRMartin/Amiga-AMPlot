/***************************************************************************

   Program:    
   File:       ReadCSSR.c
   
   Version:    V1.2a
   Date:       06.09.91
   Function:   
   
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

   ReadCSSR(fp,cssr,natom,name,title)
   ----------------------------------
   This subroutine will read a CSSR file of any size and form a linked list
   of the structure.
   This list is contained in a linked set of structures of type cssr_entry. 
   The strucure is set up by including the file "cssr.h". For details of 
   the structure, see this file.

   To define a structure list in which to store the protein, the
   user need only include the file "cssr.h", declare a pointer to a
   structure of type CSSR using the statement:
       CSSR *mycssr;
   and allocate space for the structure using the macro:
       init_cssr(mycssr);


   ReadCSSRasPDB(fp,cssr,natom)
   ----------------------------
   As ReadCSSR(), but reads the structure into a PDB type linked list.
   Atom connection information is ignored, and charges are placed into the
   B-val column.

   NormaliseCSSR(cssr,cell,alpha,beta,gamma)
   -----------------------------------------
   Given the unit cell dimensions, converts CSSR to orthonormal coordinates.

   NormalisePDB(pdb,cell,alpha,beta,gamma)
   ---------------------------------------
   Given the unit cell dimensions, converts PDB to orthonormal coordinates.

   ortho(cell,alpha,beta,gamma,amatrx,isw,ncode)
   ---------------------------------------------
   Calculates the 3x3 matrix required to convert between fractional and
   orthonormal coordinates given the unit cell dimensions.

   invert33(s,ss)
   --------------
   Simple matrix inversion of a 3x3 matrix.
****************************************************************************

   Usage:
   ======
   ReadCSSR(fp,cssr,natom,name,title)
   Input:   FILE     *fp      A pointer to type FILE in which the
                              CSSR file is stored.
            CSSR     *cssr    A pointer to the first allocated item of
                              the CSSR linked list
   Output:  int      *natom   Number of atoms read.
            char     *name    The molecule's name.
            char     *title   Title on the molecule.

   ReadCSSRasPDB(fp,pdb,natom)
                              into a PDB linked list
   Input:   FILE     *fp      A pointer to type FILE in which the
                              CSSR file is stored.
            PDB      *pdb     A pointer to the first allocated item of
                              the PDB linked list
   Output:  int      *natom   Number of atoms read.

   NormaliseCSSR(cssr,cell,alpha,beta,gamma)
   I/O:     CSSR     *cssr    Pointer to CSSR linked list
   Input:   double    cell[3]  Unit cell dimensions
                     alpha    Unit cell angles
                     beta
                     gamma

   NormalisePDB(pdb,cell,alpha,beta,gamma)
   I/O:     PDB      *pdb     Pointer to PDB linked list
   Input:   double    cell[3]  Unit cell dimensions
                     alpha    Unit cell angles
                     beta
                     gamma

   ortho(cell,alpha,beta,gamma,amatrx,isw,ncode)
   Input:   double    cell[3]  Unit cell dimensions
                     alpha    Unit cell angles
                     beta
                     gamma
   Output:  double    amatrx[3][3]   Returned conversion matrix
   Input:   int      isw      0: Frac-->Ortho,  1: Ortho-->Frac
            int      ncode    Orientation of reciprocal axes wrt true axes.
                              1: a || xo,          c* || zo
                              2: b || xo,          a* || zo
                              3: c || xo,          b* || zo
                              4: hex a & b || xo,  c* || zo
                              5: a* || xo,         c  || zo


   invert33(s,ss)
   Input:   double    s[3][3]  Input matrix
   Output:  double    ss[3][3] Ouput inverted matrix

****************************************************************************

   Revision History:
   =================
   V1.1  24.01.92 Fixed for reading files with blank link numbers.
   V1.2  01.06.92 Documented and added FPU check
   V1.2a 13.07.93 terminate() -> TERMINATE()
   11.12.26 Function definitions in ANSI style: return types given (int
            where there was none), parameters declared in the list

***************************************************************************/
#include <stdio.h>
#include <stdlib.h>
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

/**************************************************************************/
/* Prototypes
*/
int Die(char *string);
int padterm(char *string, int len);


/**************************************************************************/
#define CR 13
#define LF 10

/**************************************************************************/
/*>ReadCSSR(FILE *fp, CSSR *cssr, int *natom, char *name, char *title)
   -------------------------------------------------------------------
   Input:   FILE     *fp      A pointer to type FILE in which the
                              CSSR file is stored.
            CSSR     *cssr    A pointer to the first allocated item of
                              the CSSR linked list
   Output:  int      *natom   Number of atoms read.
            char     *name    The molecule's name.
            char     *title   Title on the molecule.
   Read a CSSR file into a CSSR linked list

   06.09.91 Original
   24.01.92 Fixed for blank link columns (V1.1)
   01.06.92 Documented
*/
int ReadCSSR(FILE  *fp,
             CSSR  *cssr,
             int   *natom,
             char  *name,
             char  *title)
{
   char  buffer[160],
         code[8];
   double cell[3],
         alpha, beta, gamma;
   int   orthonormal,
         nocharges,
         i;
   CSSR  *p;
   
   /* Use p to step through the linked list */
   p = cssr;
         
   /* Initilialise cell parameters, etc. */
   cell[0] = cell[1] = cell[2] = 1.0;
   alpha = beta = gamma = 90.0;
   name[0] = title[0] = '\0';
   
   /*** Record 1 ***/
   fgets(buffer,160,fp);
   TERMINATE(buffer);
   
   if(strlen(buffer) >= 28)
   {
      /* We can get a code name */
      strncpy(code,buffer+22,6);
      code[6] = '\0';
   }
   
   if(strlen(buffer) >= 62)
   {
      /* We can get unit cell parameters */
      sscanf(buffer+38,"%lf%lf%lf",&cell[0],&cell[1],&cell[2]);
   }
   
   /*** Record 2 ***/
   fgets(buffer,160,fp);
   TERMINATE(buffer);
   
   if(strlen(buffer) >= 45)
   {
      /* We can get cell angles */
      sscanf(buffer+21,"%lf%lf%lf",&alpha,&beta,&gamma);
   }
   
   /*** Record 3 ***/
   fgets(buffer,160,fp);
   TERMINATE(buffer);
   
   sscanf(buffer,"%d%d",natom,&orthonormal);
   strcpy(name,buffer+9);
   
   /*** Record 4 ***/
   fgets(buffer,160,fp);
   TERMINATE(buffer);
   
   sscanf(buffer+4,"%d",&nocharges);
   if(nocharges != 1) nocharges = 0;
   strcpy(title,buffer+7);
   
   /*** Remaining records represent the atoms... ***/
   for(i=0; i < *natom; i++)
   {
      fgets(buffer,160,fp);
      TERMINATE(buffer);

      /* V1.1: Initialise all links to zero */
      p->link[0] = p->link[1] = p->link[2] = p->link[3] = 
      p->link[4] = p->link[5] = p->link[6] = p->link[7] = 0;
      
      sscanf(buffer,"%d%s%lf%lf%lf%d%d%d%d%d%d%d%d",&p->atnum,
                                                  p->atnam,
                                                 &p->x,
                                                 &p->y,
                                                 &p->z,
                                                 &p->link[0],
                                                 &p->link[1],
                                                 &p->link[2],
                                                 &p->link[3],
                                                 &p->link[4],
                                                 &p->link[5],
                                                 &p->link[6],
                                                 &p->link[7]);
      if(!nocharges)
         sscanf(buffer+73,"%lf",&p->charge);
      else
         p->charge = 0.0;
         
      p->next = NULL;
         
      sscanf(buffer+83,"%d",&p->group);
      
      /* Allocate space for next record */
      if(i < *natom-1) ALLOCNEXT(p,CSSR);
      if(!p) Die("ReadCSSR() out of memory");
      p->next = NULL;
   }
   
   /* Normalise if necessary */
   if(!orthonormal) NormaliseCSSR(cssr,cell,alpha,beta,gamma);
   
   return(0);
}

/**************************************************************************/
/*>ReadCSSRasPDB(FILE *fp, PDB *pdb, int *natom)
   ---------------------------------------------
   Input:   FILE     *fp      A pointer to type FILE in which the
                              CSSR file is stored.
            PDB      *pdb     A pointer to the first allocated item of
                              the PDB linked list
   Output:  int      *natom   Number of atoms read.
   Read a CSSR file into a PDB linked list

   06.09.91 Original
   01.06.92 Documented
*/
int ReadCSSRasPDB(FILE  *fp,
                  PDB   *pdb,
                  int   *natom)
{
   char  buffer[160],
         code[8];
   double cell[3],
         alpha, beta, gamma;
   int   orthonormal,
         nocharges,
         i,
         link[8];
   char  title[80],
         name[80];
   PDB   *p;
   
   /* Use p to step through the linked list */
   p = pdb;
         
   /* Initilialise cell parameters, etc. */
   cell[0] = cell[1] = cell[2] = 1.0;
   alpha = beta = gamma = 90.0;
   name[0] = title[0] = '\0';
   
   /*** Record 1 ***/
   fgets(buffer,160,fp);
   TERMINATE(buffer);
   
   if(strlen(buffer) >= 28)
   {
      /* We can get a code name */
      strncpy(code,buffer+22,6);
      code[6] = '\0';
   }
   
   if(strlen(buffer) >= 62)
   {
      /* We can get unit cell parameters */
      sscanf(buffer+38,"%lf%lf%lf",&cell[0],&cell[1],&cell[2]);
   }
   
   /*** Record 2 ***/
   fgets(buffer,160,fp);
   TERMINATE(buffer);
   
   if(strlen(buffer) >= 45)
   {
      /* We can get cell angles */
      sscanf(buffer+21,"%lf%lf%lf",&alpha,&beta,&gamma);
   }
   
   /*** Record 3 ***/
   fgets(buffer,160,fp);
   TERMINATE(buffer);
   
   sscanf(buffer,"%d%d",natom,&orthonormal);
   strcpy(name,buffer+9);
   
   /*** Record 4 ***/
   fgets(buffer,160,fp);
   TERMINATE(buffer);
   
   sscanf(buffer+4,"%d",&nocharges);
   if(nocharges != 1) nocharges = 0;
   strcpy(title,buffer+7);
   
   /*** Remaining records represent the atoms... ***/
   for(i=0; i < *natom; i++)
   {
      fgets(buffer,160,fp);
      TERMINATE(buffer);
      
      sscanf(buffer,"%d%s%lf%lf%lf%d%d%d%d%d%d%d%d",&p->atnum,
                                                  p->atnam,
                                                 &p->x,
                                                 &p->y,
                                                 &p->z,
                                                 &link[0],
                                                 &link[1],
                                                 &link[2],
                                                 &link[3],
                                                 &link[4],
                                                 &link[5],
                                                 &link[6],
                                                 &link[7]);
      strcpy(p->junk,"ATOM   ");
      padterm(p->atnam,4);
      strcpy(p->resnam,"ATM ");
      strcpy(p->insert," ");
      strcpy(p->chain," ");
      p->occ = 1.0;
      p->resnum = 1;
      p->next = NULL;
      
      if(!nocharges)
         sscanf(buffer+73,"%lf",&p->bval);
      else
         p->bval = 0.0;
         
      /* Allocate space for next record */
      if(i < *natom-1) ALLOCNEXT(p,PDB);
      if(!p) Die("ReadCSSRasPDB() out of memory");
      p->next = NULL;
   }
   
   /* Normalise if necessary */
   if(!orthonormal) NormalisePDB(pdb,cell,alpha,beta,gamma);
   
   return(0);
}

/**************************************************************************/
/*>NormaliseCSSR(CSSR *cssr, double cell[3], double alpha, 
                 double beta, double gamma)
   -----------------------------------------------------
   I/O:     CSSR     *cssr    Pointer to CSSR linked list
   Input:   double    cell[3]  Unit cell dimensions
                     alpha    Unit cell angles
                     beta
                     gamma
   Convert a CSSR linked list in fractional coordinates to orthonormal

   06.09.91 Original
   01.06.92 Documented
*/
int NormaliseCSSR(CSSR *cssr,
                  double cell[3],
                  double alpha,
                  double beta,
                  double gamma)
{
   int   ncode = 1,           /* Assume a* along X and c* || Z       */
         isw   = 0;           /* Fractional-->Orthonormal            */
   double matrix[3][3],        /* Normalisation matrix                */
         tempx,tempy,tempz;   /* Used during matrix multiplication   */
   CSSR  *p;
   
   ortho(cell,alpha,beta,gamma,matrix,isw,ncode);
   
   /* Now multiply the coordinates by the matrix */
   for(p=cssr;p;NEXT(p))
   {
/**** Original code has this which uses only the RU part of the matrix...
      tempz = p->x * matrix[2][0] +
              p->y * matrix[2][1] +
              p->z * matrix[2][2];
      tempy = p->x * matrix[1][0] +
              p->y * matrix[1][1];
      tempx = p->x * matrix[0][0];
****/
      tempx = p->x * matrix[0][0] +
              p->y * matrix[0][1] +
              p->z * matrix[0][2];
      tempy = p->x * matrix[1][0] +
              p->y * matrix[1][1] +
              p->z * matrix[1][2];
      tempz = p->x * matrix[2][0] +
              p->y * matrix[2][1] +
              p->z * matrix[2][2];

      
      p->x = tempx;
      p->y = tempy;
      p->z = tempz;
   }
   
   return(0);
}

/**************************************************************************/
/*>NormalisePDB(PDB *pdb, double cell[3], double alpha,
                double beta, double gamma)
   --------------------------------------------------
   I/O:     PDB      *pdb     Pointer to PDB linked list
   Input:   double    cell[3]  Unit cell dimensions
                     alpha    Unit cell angles
                     beta
                     gamma
   Convert a PDB linked list in fractional cooridinates to orthonormal

   06.09.91 Original
   01.06.92 Documented
*/
int NormalisePDB(PDB   *pdb,
                 double cell[3],
                 double alpha,
                 double beta,
                 double gamma)
{
   int   ncode = 1,           /* Assume a* along X and c* || Z       */
         isw   = 0;           /* Fractional-->Orthonormal            */
   double matrix[3][3],        /* Normalisation matrix                */
         tempx,tempy,tempz;   /* Used during matrix multiplication   */
   PDB   *p;
   
   ortho(cell,alpha,beta,gamma,matrix,isw,ncode);
   
   /* Now multiply the coordinates by the matrix */
   for(p=pdb;p;NEXT(p))
   {
/**** Original code has this which uses only the RU part of the matrix...
      tempz = p->x * matrix[2][0] +
              p->y * matrix[2][1] +
              p->z * matrix[2][2];
      tempy = p->x * matrix[1][0] +
              p->y * matrix[1][1];
      tempx = p->x * matrix[0][0];
****/
      tempx = p->x * matrix[0][0] +
              p->y * matrix[0][1] +
              p->z * matrix[0][2];
      tempy = p->x * matrix[1][0] +
              p->y * matrix[1][1] +
              p->z * matrix[1][2];
      tempz = p->x * matrix[2][0] +
              p->y * matrix[2][1] +
              p->z * matrix[2][2];

      
      p->x = tempx;
      p->y = tempy;
      p->z = tempz;
   }
   
   return(0);
}
/**************************************************************************/
/*>ortho(double cell[3], double alpha, double beta, double gamma,
         double amatrx[3][3], int isw, int ncode)
   ----------------------------------------------------------
   Input:   double    cell[3]  Unit cell dimensions
                     alpha    Unit cell angles
                     beta
                     gamma
   Output:  double    amatrx[3][3]   Returned conversion matrix
   Input:   int      isw      0: Frac-->Ortho,  1: Ortho-->Frac
            int      ncode    Orientation of reciprocal axes wrt true axes.
                              1: a || xo,          c* || zo
                              2: b || xo,          a* || zo
                              3: c || xo,          b* || zo
                              4: hex a & b || xo,  c* || zo
                              5: a* || xo,         c  || zo

   Function to calculate a matrix which will convert between fractional and
   orthonormal coordinates given unit cell dimensions and angles.
   ncode defines the orientation of the reciprocal axes wrt the real axes.

   06.09.91 Original
   01.06.92 Documented
*/
int ortho(double cell[3],          /* Cell dimensions                     */
          double alpha,            /* Cell angles                         */
          double beta,
          double gamma,
          double amatrx[3][3],     /* Returned conversion matrix          */
          int   isw,              /* 0: Frac-->Ortho,  1: Ortho-->Frac   */
          int   ncode)            /* Orientation of reciprocal axes      */
{
   double ro[3][3],
         rf[3][3],
         conv = PI/180.0,
         a     = cell[0],
         b     = cell[1],
         c     = cell[2],
         sina,    cosa,
         sinb,    cosb,
         sing,    cosg,
         sinas,   cosas,
         sinbs,   cosbs,
         sings,   cosgs;
   int   i, j;
         
   /* Convert angles to rad's */
   alpha *= conv;
   beta  *= conv;
   gamma *= conv;
   
   /* Check code */
   if(ncode==0) ncode = 1;
        
        
   /* Get sin's and cos's */
   sina  = (double)sin((double)alpha);
   cosa  = (double)cos((double)alpha);
   sinb  = (double)sin((double)beta);
   cosb  = (double)cos((double)beta);
   sing  = (double)sin((double)gamma);
   cosg  = (double)cos((double)gamma);
   cosbs = (cosa*cosg-cosb)/(sina*sing);
   sinbs = sqrt(1.0-cosbs*cosbs);
   cosas = (cosg*cosb-cosa)/(sinb*sing);
   sinas = sqrt(1.0-cosas*cosas);
   cosgs = (cosa*cosb-cosg)/(sina*sinb);
   sings = sqrt(1.0-cosgs*cosgs);
   
   for(i=0;i<3;i++)
      for(j=0;j<3;j++)
         ro[i][j] = 0.0;
         
   switch(ncode)
   {
   case 1:
      ro[0][0] = a;
      ro[0][1] = b*cosg;
      ro[0][2] = c*cosb;
      ro[1][0] = 0.0;
      ro[1][1] = b*sing;
      ro[1][2] = -c*sinb*cosas;
      ro[2][0] = 0.0;
      ro[2][1] = 0.0;
      ro[2][2] = c*sinb*sinas;
      break;
   case 2:
      ro[2][0] = a*sing*sinbs;
      ro[2][1] = 0.0;
      ro[2][2] = 0.0;
      ro[0][0] = a*cosg;
      ro[0][1] = b;
      ro[0][2] = c*cosa;
      ro[1][0] = -a*sing*cosbs;
      ro[1][1] = 0.0;
      ro[1][2] = c*sina;
      break;
   case 3:
      ro[1][0] = a*sinb;
      ro[1][1] = -b*sina*cosgs;
      ro[1][2] = 0.0;
      ro[2][0] = 0.0;
      ro[2][1] = b*sina*sings;
      ro[2][2] = 0.0;
      ro[0][0] = a*cosb;
      ro[0][1] = b*cosa;
      ro[0][2] = c;
      break;
   case 4:
      /* Gerard Bricogne's orthogonal System for P3:
         xo =  a + b
         yo = -a + b
      */
      ro[2][2] = c;
      ro[0][0] = a/2.0;
      ro[0][1] = a/2.0;
      ro[0][2] = 0.0;
      ro[1][0] = -a*sing;
      ro[1][1] = a*sing;
      ro[1][2] = 0.0;
      break;
   case 5:
      /* Rollet matrix as used in Cambridge */
      ro[0][0] = a*sinb*sings;
      ro[0][1] = 0.0;
      ro[0][2] = 0.0;
      ro[2][0] = a*cosb;
      ro[2][1] = b*cosa;
      ro[2][2] = c;
      ro[1][0] = -a*sinb*cosgs;
      ro[1][1] = b*sina;
      ro[1][2] = 0.0;
      break;
   }

   invert33(ro,rf);
   for(i=0;i<3;i++)
   {
      for(j=0;j<3;j++)
      {
         if(isw)
            amatrx[j][i] = rf[j][i];
         else
            amatrx[j][i] = ro[j][i];
      }
   }

   return(0);
}
/**************************************************************************/
/*>invert33(double s[3][3], double ss[3][3])
   ---------------------------------------
   Input:   double    s[3][3]  Input matrix
   Output:  double    ss[3][3] Ouput inverted matrix
   Invert a 3x3 matrix

   06.09.91 Original
   01.06.92 Documented
*/
int invert33(double s[3][3],
             double ss[3][3])
{
   int   i,  j,
         i1, j1,
         i2, j2;
   double det;
       
   for(i=0;i<3;i++)
      for(j=0;j<3;j++)
         ss[i][j] = 0.0;
         
   det = 0.0;
   for(j=0;j<3;j++)
   {
      for(i=0;i<3;i++)
      {
         switch(i)
         {
         case 0:
            i1 = 2;
            i2 = 3;
            break;
         case 1:
            i1 = 1;
            i2 = 3;
            break;
         case 3:
            i1 = 1;
            i2 = 2;
            break;
         }
         switch(j)
         {
         case 0:
            j1 = 2;
            j2 = 3;
            break;
         case 1:
            j1 = 1;
            j2 = 3;
            break;
         case 3:
            j1 = 1;
            j2 = 2;
            break;
         }
         ss[i][j] = (double)pow((double)-1.0,(double)(i+j)) * 
                    (s[j1][i1] * s[j2][i2] - s[j2][i1] * s[j1][i2]);
      }
   }
   det = s[0][0]*ss[0][0] + s[0][1]*ss[1][0] + s[0][2]*ss[2][0];
   det = 1.0/det;
   
   for(i=0;i<3;i++)
      for(j=0;j<3;j++)
         ss[i][j] = det*ss[i][j];

   return(0);
}
