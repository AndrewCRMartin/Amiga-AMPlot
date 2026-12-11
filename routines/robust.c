/***************************************************************************

   Program:    
   File:       robust.c 
   
   Version:    V1.0
   Date:       11.07.90
   Function:   Performs robust straight line fitting.
   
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

   Translated and adapted from the routines in Numerical Recipes.
               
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
   Fits y = a+bx by the criterion of least absolute deviations.
   X and Y are input data of length ndata.
   Parimeters a and b are output with abdev, the mean absolute
   deviation (in y) of the input points from the fitted line.

****************************************************************************

   Usage:
   ======
   medfit(X,Y,ndata,a,b,abdev)
   Input:   double    *X          X data
                     *Y          Y data
            int      ndata       Number of data points
   Input:   double    *a          Parameter a
                     *b          Parameter b
                     *abdev      Mean absolute deviation in y
                     
   Fits y = a+bx by the criterion of least absolute deviations.
   X and Y are input data of length ndata.
   Parimeters a and b are output with abdev, the mean absolute
   deviation (in y) of the input points from the fitted line.
   Communicates with rofunc() via global variables.
   
   
   
   double rofunc(b)
   Input:   double    b           Parameter b
   
   Evaluates the rhs of the equation:
   $$ 0=\sum_{i=1}^N x_i mbox{sgn}(y_i - a - bx_i) $$
   Communicates with medfit() via global variables.
   
   
   
   double sign(a,b)
   Input:   double    a,b
   
   Returns the absolute value of a with the sign of b.
   
   
   
   sort(n,arrin)
   Input:   int      n           Length of the array
   I/O:     double    *arrin      Array to be sorted
   
   Sorts array arrin of length n by Heapsort.
   
****************************************************************************

   Revision History:
   =================
   11.12.26 Function definitions in ANSI style: return types given (int
            where there was none), parameters declared in the list

***************************************************************************/

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#ifdef FPU
#include <m68881.h>
#endif

/*------------------------------------------------------------------------*/
double sign(double a, double b)
{
   double retval;
   
   if(b<0.0) retval = -abs(a);
   else      retval =  abs(a);
   
   return(retval);
}

/*------------------------------------------------------------------------*/
int sort(int n, double *arrin)
{  int l,ir,i,j;
   double q;
   
   l = n/2+1;
   ir = n;
   
   for(;;)
   {
      if(l>1)
      {
         q=arrin[--l - 1];
      }
      else
      {
         q=arrin[ir-1];
         arrin[ir-1]=arrin[0];
         if(--ir == 1)
         {
            arrin[0] = q;
            return(0);
         }
      }
      i=l;
      j = l+l;
      
      while(j<=ir)
      {
         if(j<ir)
         {
            if(arrin[j-1] < arrin[j]) j++;
         }
         if(q < arrin[j-1])
         {
            arrin[i-1] = arrin[j-1];
            i=j;
            j+=j;
         }
         else
         {
            j=ir+1;
         }
      }
      arrin[i-1]=q;
   }
   return(0);
}


/***************************************************************************
   Global variables for communication between medfit() and rofunc()
***************************************************************************/

static int    ROB_ndatat;
static double *ROB_xt,
              *ROB_yt,
              *ROB_arr,
              ROB_aa,
              ROB_abdevt;

/*------------------------------------------------------------------------*/
double rofunc(double b)
{
   int n1,
       nml,
       nmh,
       j;
   double sum,
         d;
   
   n1     = ROB_ndatat+1;
   nml    = n1/2;
   nmh    = n1-nml;
   for(j=1; j<=ROB_ndatat; j++)
      ROB_arr[j-1]=ROB_yt[j-1]-b*ROB_xt[j-1];
   sort(ROB_ndatat,ROB_arr);
   ROB_aa     = 0.5*(ROB_arr[nml-1]+ROB_arr[nmh-1]);
   sum    = 0.0;
   ROB_abdevt = 0.0;
   for(j=1; j<=ROB_ndatat; j++)
   {
      d      = ROB_yt[j-1]-(b*ROB_xt[j-1]+ROB_aa);
      ROB_abdevt = ROB_abdevt+abs(d);
      sum   += ROB_xt[j-1]*sign(1.0,d);
   }
   return(sum);
}

/*------------------------------------------------------------------------*/
int medfit(double *X, double *Y, int ndata, double *a, double *b, double *abdev)
{
   double sx,sy,sxy,sxx,
         del,bb,chisq,
         sigb,b1,b2,f,f1,f2;
   int   j;
   
   ROB_xt  = (double *)malloc(ndata * sizeof(double));
   ROB_yt  = (double *)malloc(ndata * sizeof(double));
   ROB_arr = (double *)malloc(ndata * sizeof(double));
   
   sx=0.0;  sy=0.0;
   sxy=0.0; sxx=0.0;

   for(j=0; j<ndata; j++)
   {
      ROB_xt[j] = X[j];
      ROB_yt[j] = Y[j];
      sx   += X[j];
      sy   += Y[j];
      sxy  += X[j] * Y[j];
      sxx  += X[j] * X[j];
   }
   ROB_ndatat = ndata;
   
   /* Least-squares solution */
   del = ndata*sxx  - sx*sx;
   ROB_aa  = (sxx*sy    - sx*sxy)/del;
   bb  = (ndata*sxy - sx*sy)/del;
   
   chisq=0.0;
   
   for(j=0; j<ndata; j++)
      chisq += ((Y[j]-(ROB_aa+bb*X[j]))*(Y[j]-(ROB_aa+bb*X[j])));
   sigb = sqrt(chisq/del);
   b1   = bb;
   f1   = rofunc(b1);
   b2   = bb+sign((3.0*sigb),f1);
   f2   = rofunc(b2);
   while(f1*f2 > 0.0)
   {
      bb = 2.0 * b2 - b1;
      b1 = b2;
      f1 = f2;
      b2 = bb;
      f2 = rofunc(b2);
   }
   sigb *= 0.01;
   while(abs(b2-b1) > sigb)
   {
      bb = 0.5*(b1+b2);
      if(bb==b1 || bb==b2) break;
      f = rofunc(bb);
      if(f*f1 >= 0.0)
      {
         f1 = f;
         b1 = bb;
      }
      else
      {
         f2 = f;
         b2 = bb;
      }
   }
   *a     = ROB_aa;
   *b     = bb;
   *abdev = ROB_abdevt/ndata;
   free(ROB_xt);
   free(ROB_yt);
   free(ROB_arr);
   return(0);
}
