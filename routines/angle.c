/***************************************************************************

   Program:    
   File:       angle.c
   
   Version:    V1.4FPU
   Date:       07.02.89
   Function:   Calculates angles and torsions in 3D
   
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
   Written:    While at:
               Laboratory of Molecular Biophysics
               South Parks Road
               Oxford
               OX1 3QU
               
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
   These routines return angles and torsion angles. The definition of a
   torsion angle is the chemical definition:
   i.e. Assuming the atoms are co-planar:
            A---B          A---B
                | = 0.0        |  = 180.0
                |              |
            D---C              C---D

****************************************************************************

   Usage:
   ======
   double angle(xi,yi,zi,xj,yj,zj,xk,yk,zk)
   Input:   double    xi,yi,zi    Input coordinates
                     xj,yj,zj
                     xk,yk,zk
   Returns: double                The angle between the 3 atoms


   double phi(xi,yi,zi,xj,yj,zj,xk,yk,zk,xl,yl,zl)
   Input:   double    xi,yi,zi    Input coordinates
                     xj,yj,zj
                     xk,yk,zk
                     xl,yl,zl
   Returns: double                The torsion angle between the 4 atoms


   double simpleang(ang)
   Input:   double    ang         An angle
   Returns: double                Simplified angle
   
   Simplifies a signed angle to an unsigned angle <=2*PI
****************************************************************************

   Revision History:
   =================
   V1.1     17.02.91
   Corrected comments to new standard and added phi()
   V1.2     04.03.91
   angle() and phi() now return _correct_ values!
   V1.3     01.06.92
   ANSIed
   V1.4     08.12.92
   Changed abs() to ABS() from macros.h

***************************************************************************/
#include <math.h>

#ifdef FPU
#include <m68881.h>
#endif

#include "mylib:biop.h"
#include "mylib:macros.h"

/***************************************************************************/
/*>double angle(double xi,double yi,double zi,double xj,double yj,
               double zj,double xk,double yk,double zk)
   ---------------------------------------------------------
   Input:   double    xi,yi,zi    Input coordinates
                     xj,yj,zj
                     xk,yk,zk
   Returns: double                The angle between the 3 atoms
*/
double angle(double xi,
            double yi,
            double zi,
            double xj,
            double yj,
            double zj,
            double xk,
            double yk,
            double zk)
{
   double qx,qy,qz,sq,px,py,pz,sp,cosa2,a2;

   px = xi - xj;
   py = yi - yj;
   pz = zi - zj;
   sp = sqrt(px * px + py * py + pz * pz);

   qx = xk - xj;
   qy = yk - yj;
   qz = zk - zj;
   sq = sqrt(qx * qx + qy * qy + qz * qz);

   cosa2 = (qx * px + qy * py + qz * pz) / (sp * sq);
   a2 = acos(cosa2);

   return(a2);
}

/**************************************************************************/
/*>double phi(double xi,double yi,double zi,double xj,double yj,double zj,
             double xk,double yk,double zk,double xl,double yl,double zl)
   ----------------------------------------------------------------
   Input:   double    xi,yi,zi    Input coordinates
                     xj,yj,zj
                     xk,yk,zk
                     xl,yl,zl
   Returns: double                The torsion angle between the 4 atoms
*/
double phi(double xi,
          double yi,
          double zi,
          double xj,
          double yj,
          double zj,
          double xk,
          double yk,
          double zk,
          double xl,
          double yl,
          double zl)
{
   double xij,yij,zij,
         xkj,ykj,zkj,
         xkl,ykl,zkl,
         dxi,dyi,dzi,
         gxi,gyi,gzi,
         bi,bk,ct,
         boi2,boj2,
         z1,z2,ap,s,
         bioj,bjoi;


   xij = xi - xj;
   yij = yi - yj;
   zij = zi - zj;
   xkj = xk - xj;
   ykj = yk - yj;
   zkj = zk - zj;
   xkl = xk - xl;
   ykl = yk - yl;
   zkl = zk - zl;

   dxi = yij * zkj - zij * ykj;
   dyi = zij * xkj - xij * zkj;
   dzi = xij * ykj - yij * xkj;
   gxi = zkj * ykl - ykj * zkl;
   gyi = xkj * zkl - zkj * xkl;
   gzi = ykj * xkl - xkj * ykl;

   bi = dxi * dxi + dyi * dyi + dzi * dzi;
   bk = gxi * gxi + gyi * gyi + gzi * gzi;
   ct = dxi * gxi + dyi * gyi + dzi * gzi;

   boi2 = 1./bi;
   boj2 = 1./bk;
   bi  = sqrt(bi);
   bk  = sqrt(bk);
   z1  = 1./bi;
   z2  = 1./bk;
   bioj = bi * z2;
   bjoi = bk * z1;
   ct  = ct * z1 * z2;
   if (ct >  1.0)   ct = 1.0;
   if (ct < (-1.0)) ct = -1.0;
   ap  = acos(ct);

   s = xkj * (dzi * gyi - dyi * gzi)
     + ykj * (dxi * gzi - dzi * gxi)
     + zkj * (dyi * gxi - dxi * gyi);

   if (s < 0.0) ap = -ap;

   ap = (ap > 0.0) ? PI-ap : -(PI+ap);

   return(ap);
}

/**************************************************************************/
/*>double simpleangle(double ang)
   ----------------------------
   Input:   double    ang         An angle
   Returns: double                Simplified angle
   
   Simplifies a signed angle to an unsigned angle <=2*PI
*/
double simpleangle(double ang)
{
   /* Reduce to less than 360 degrees */
   while(ang > 2*PI) ang -= 2*PI;
   
   if(ang >= 0.0 && ang <= PI)         /* 1st & 2nd quadrant +ve  */
      return(ang);
   else if(ang > PI)                   /* 3rd & 4th quadrant +ve  */
      ang = 2*PI - ang;
   else if(ang < 0.0 && ang > -PI)     /* 1st & 2nd quadrant -ve  */
      ang = ABS(ang);
   else                                /* 3rd & 4th quadrant -ve  */
      ang = 2*PI + ang;
   
   return(ang);
}
