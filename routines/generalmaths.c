/***************************************************************************

   Program:    
   File:       generalmaths.c
   
   Version:    V1.1
   Date:       06.02.91
   Function:   Generally useful maths routines
   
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
   These are generally useful C maths routines:
   
   double trueangle(opp,adg)
   CheckForLog(arr,n)
   double alog(x)

****************************************************************************

   Usage:
   ======
   double trueangle(opp,adg)
   Input:      double  opp           Opposite length
               double  adj           Adjacent length
   Returns:    double                The true angle between 0 and 2PI
   
   This routine returns the true angle give opp and adj, taking account of
   positive and negative distances
   
   
   
   CheckForLog(arr,n)
   Inputs:  double    *arr     Pointer to the start of a double array
            int      n        Number of items in the array.
   Returns: int               1: All items in the array are > 0.0;
                              0: An item was found <= 0.0
   This routine checks an array for zero or negative values, so you won't
   crash when taking logs.
   
   
   
   double alog(x)
   Inputs:  double    x        A doubleing point value
   Returns: double             The alog() (base 10) of the input value
                              
   This routine calculates and anti-log to base 10

****************************************************************************

   Revision History:
   =================
   V1.1  13.07.93 Added FPU check
   11.12.26 Function definitions in ANSI style: return types given (int
            where there was none), parameters declared in the list

***************************************************************************/
#include <math.h>

#ifdef FPU
#include <m68881.h>
#endif

#include "generalmaths.h"

/*------------------------------------------------------------------------*/
double trueangle(double opp, double adj)
{
   double theta;
   
   if(adj==0.0)
   {
      if(opp > 0.0) theta = PI/2.0;
      else          theta = 3*PI/2.0;
   }
   else
   {
      theta = atan(opp/adj);
      if(opp<0.0 && adj>0.0) theta += (2*PI);
      if(adj<0.0) theta += PI;
   }
   return(theta);
}

/*------------------------------------------------------------------------*/
int CheckForLog(double *arr, int n)
{
   int j;
   
   for(j=0;j<n;j++)
      if(arr[j] <= 0.0) return(0);
      
   return(1);
}

/*------------------------------------------------------------------------*/
double alog(double x)
{
   double retval;
   int   factor=0;
   
   if(x < 0.0)
   {
      while(x < 0.0)
      {
         factor++;
         x += 1.0;
      }
      retval = pow((double)10,(double)x);
      retval /= pow((double)10,(double)factor);
   }
   else
   {
      retval = pow((double)10,(double)x);
   }
   return(retval);
}

