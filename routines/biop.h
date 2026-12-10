/***************************************************************************

   Program:    
   File:       Biop.h
   
   Version:    V1.0
   Date:       17.02.91
   Function:   Function prototypes for Biop library
   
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

***************************************************************************/

/********* Prototypes for functions defined in angle.c **********/
double angle(double xi,double yi,double zi,
            double xj,double yj,double zj,
            double xk,double yk,double zk);
double phi(double xi,double yi,double zi,
          double xj,double yj,double zj,
          double xk,double yk,double zk,
          double xl,double yl,double zl);
double simpleangle(double ang);