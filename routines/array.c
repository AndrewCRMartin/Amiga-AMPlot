/****************************************************************************

   Program:    
   File:       Array.c
   
   Version:    V1.0
   Date:       07.10.92
   Function:   Create a 2-dimensional array
   
   Copyright:  SciTech Software 1992
   Author:     Dr. Andrew C. R. Martin
   Address:    SciTech Software
               23, Stag Leys,
               Ashtead,
               Surrey,
               KT21 2TD.
   Phone:      +44 (0372) 275775
   EMail:      UUCP: cbmuk!cbmuka!scitec!amartin
               JANET: andrew@uk.ac.ox.biop
               
*****************************************************************************

   This program is not in the public domain, but it may be freely copied
   and distributed for no charge providing this header is included.
   The code may be modified as required, but any modifications must be
   documented so that the person responsible can be identified. If someone
   else breaks this code, I don't want to be blamed for code that does not
   work! The code may not be sold commercially without prior permission from
   the author, although it may be given away free with commercial products,
   providing it is made clear that this program is free and that the source
   code is provided with the program.

*****************************************************************************

   Description:
   ============
   Creates a 2D array where the first dimension is a set of pointers. This
   is better for passing into subroutines than the conventional C method
   of simply declaring:
      TYPE  matrix[10][10];
   which, when passed to a fuunction, loses the concept of dimensions
   unless the matrix is explicitly defined with these dimension in the
   function.
   
   This routine creates an array of pointers to 1-D arrays and can thus be
   passed to functions successfully.

*****************************************************************************

   Usage:
   ======
   matrix = (TYPE **)Array2D(sizeof(TYPE), nrows, ncolumns);
   
   e.g.
   matrix = (float **)Array2D(sizeof(float), 10, 10);
   
   Returns NULL (having freed any allocated memory) if there is a problem.

*****************************************************************************

   Revision History:
   =================

****************************************************************************/
#include <stdlib.h>
#include <ctype.h>

#ifndef TRUE
#define TRUE  1
#define FALSE 0
#endif

/***************************************************************************/
/*>char **Array2D(int size, int dim1, int dim2)
   --------------------------------------------
   Create a 2D array of elements of size `size' with dimensions `dim1' rows
   by `dim2' columns.
   07.10.92 Original
*/
char **Array2D(int size, 
               int dim1, 
               int dim2)
{
   char  **array  = NULL;
   int   i,
         error    = FALSE;
   
   if((array = (char **)malloc(dim1 * sizeof(char *))) == NULL)
      return(NULL);
      
   for(i=0; i<dim1; i++)   array[i] = NULL;
   for(i=0; i<dim1; i++)
   {
      if((array[i] = (char *)malloc(dim2 * size)) == NULL)
      {
         error = TRUE;
         goto crapout;
      }
   }
   
   return(array);
   
crapout:
   for(i=0; i<dim1; i++)   if(array[i]) free(array[i]);
   free(array);
   return(NULL);
}

/***************************************************************************/
/*>void FreeArray2D(char **array, int dim1, int dim2)
   --------------------------------------------------
   Frees a 2D array with dimensions `dim1' rows by `dim2' columns.
   07.10.92 Original
*/
void FreeArray2D(char   **array,
                 int    dim1, 
                 int    dim2)
{
   int   i;
   
   if(array)
   {
      for(i=0; i<dim1; i++)   if(array[i]) free(array[i]);
      free(array);
   }
}

