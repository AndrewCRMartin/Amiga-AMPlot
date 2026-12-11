/***************************************************************************

   Program:    
   File:       indexf.c
   
   Version:    V1.2FPU
   Date:       19.07.93
   Function:   Index heapsort a double array
   
   Copyright:  SciTech Software 1991
   Author:     Andrew C. R. Martin
   Address:    SciTech Software
               23, Stag Leys,
               Ashtead,
               Surrey,
               KT21 2TD.
   Phone:      +44 (0372) 275775
   EMail:      UUCP: cbmuk!scitec!amartin
               JANET: andrew@uk.ac.ox.biop
   Written while at:
               Laboratory of Mathematical Biology,
               National Institue for Medical Research,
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
   This routine uses a heapsort to index a floating point array
   such that arrin[indx[j]] is in ascending order with j.
   It is modified from the FORTRAN version in 'Numerical Recipes'
   Page 233. This version correctly sorts from array element 0
   as opposed to 1 in the FORTRAN version.

****************************************************************************

   Usage:
   ======
   indexf(n,arrin,indx)
   Input:  n      int      Number of elements in array
           arrin  *double   Array to be indexed
   Output: indx   *int     Index array

****************************************************************************

   Revision History:
   =================
   V1.0  23.06.90 Original
   V1.1  01.06.92 ANSIed and autodoc'd
   V1.2  19.07.93 Corrected bug (said j=l+1 rather than j=l+l). Oops!
   11.12.26 Function definitions in ANSI style: return types given (int
            where there was none), parameters declared in the list

***************************************************************************/
#include <math.h>

#ifdef FPU
#include <m68881.h>
#endif

/***************************************************************************/
/*>indexf(int n, double *arrin, int *indx)
   --------------------------------------
   Input:  n      int      Number of elements in array
           arrin  *double   Array to be indexed
   Output: indx   *int     Index array
   
   Index an array by Heapsort.
   
   03.06.90 Original
   01.06.92 ANSIed and autodoc'd
*/
int indexf(int     n,
           double   *arrin, 
           int     *indx)
{
   int   i,j,l,ir,indxt;
   double q;

#ifdef TRACE
   printf("Entered indexf()\n");
#endif
   for(j=0; j<n; j++) indx[j]=j;

   l=n/2+1;
   ir=n;

   while(1)
   {
      if(l>1)
      {
         indxt=indx[--l - 1];
         q=arrin[indxt];
      }
      else
      {
         indxt=indx[ir-1];
         q=arrin[indxt];
         indx[ir-1]=indx[0];
         if(--ir == 1)
         {
            indx[0]=indxt;
            return(0);
         }
      }
      i=l;
      j=l+l;

      while(j<=ir)
      {
         if(j<ir)
         {
            if(arrin[indx[j-1]] < arrin[indx[j]]) j++;
         }
         if(q<arrin[indx[j-1]])
         {
            indx[i-1]=indx[j-1];
            i=j;
            j+=j;
         }
         else
         {
            j=ir+1;
         }
      }
      indx[i-1]=indxt;
   }
}

/***************************************************************************/
#ifdef DEMO
#include <stdio.h>
int main(void)
{
   double values[10];
   int   indx[10],j;

   values[0] = 1.5;
   values[1] = 15.5;
   values[2] = 25.2;
   values[3] = 1.47;
   values[4] = 2.64;
   values[5] = 2.766;
   values[6] = 25.457;
   values[7] = 290.536;
   values[8] = 5.43;
   values[9] = 7.98;

   indexf(10,values,indx);

   for(j=0; j<10; j++)
      printf("%d %lf\n",indx[j],values[indx[j]]);
}
#endif
