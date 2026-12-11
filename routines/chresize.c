/***************************************************************************

   Program:    
   File:       chresize.c
   
   Version:    V1.1
   Date:       24.09.91
   Function:   Resize a character array
   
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
   chresize() takes an array with its old size (in bytes) and redimensions 
   it to a new size.

****************************************************************************

   Usage:
   ======
   chresize(array, insize, outsize)
   I/O:     char     **array     The array to be redimensioned
   In:      int      insize      Size (in bytes) of the input array
            int      outsize     Size (in bytes) of the output array
            
   The routine should be called thus:
   char *array;
   array = (char *)malloc(insize * sizeof(char));
   chresize(&array, insize * sizeof(char), outsize * sizeof(char));
   
   The routine can also be used to resize non-character arrays:
   int *array;
   array = (int *)malloc(insize * sizeof(int));
   chresize((char **)&array, insize * sizeof(int), outsize * sizeof(int));

****************************************************************************

   Revision History:
   =================
   V1.1  08.12.92
   Includes stdlib.h
   11.12.26 Function definitions in ANSI style: return types given (int
            where there was none), parameters declared in the list

***************************************************************************/

#include <stdlib.h>

int chresize(char **array,
             int  insize, 
             int  outsize)
{
   char *newarr;
   int   j;
   
   newarr = (char *)malloc(outsize);
   for(j=0; j<insize; j++) newarr[j] = (*array)[j];
   free(*array);
   
   *array = newarr;
   
   return(0);
}

/**************************************************************************/
#ifdef DEMO

#include <stdio.h>

int main(void)
{
   int *seq,
       j;
   
   /*** Allocate space for array and initialise it */
   seq = (int *)malloc(10 * sizeof(int));
   for(j=0; j<10; j++) seq[j] = j;

   /*** Display it */
   printf("Input array:  ");
   for(j=0;j<10;j++) printf("%d ",seq[j]);
   printf("\n");

   /*** Resize the array */
   chresize((char **)&seq,10*sizeof(int),20*sizeof(int));

   /*** Fill in the new part of the array */
   for(j=10; j<20; j++) seq[j] = j;

   /*** Display it */
   printf("Output array: ");
   for(j=0;j<20;j++) printf("%d ",seq[j]);
   printf("\n");

   exit(0);
}

#endif