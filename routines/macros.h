/***************************************************************************
   Program:    
   File:       Macros.h
   
   Version:    V2.0
   Date:       06.02.91
   Function:   Useful macros
   
   Copyright:  SciTech Software 1991
   Author:     Andrew C. R. Martin
   Address:    SciTech Software
               23, Stag Leys,
               Ashtead,
               Surrey,
               KT21 2TD.
   Phone:      +44 (0372) 275775
   EMail:      UUCP:  cbmuk!cbmuka!scitec!amartin
		      amartin@scitec.adsp.sub.org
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
   If not Amiga defines abs().
   Defines max(), min() and PI if not done.
   Defines list handling macros.
   Defines newline() and toggle() macros.
   
****************************************************************************

   Usage:
   ======
   init(x,y)            Initialise list of name x and type y. 
                        Set x->next to NULL
   INIT(x,y)            Ditto
   INITPREV(x,y)        Ditto, but also sets x->prev to NULL
   NEXT(x)              Step on in linked list
   PREV(x)              Step back in linked list
   ALLOCNEXT(x,y)       Allocate next item in list and step on
   ALLOCNEXTPREV(x,y)   Allocate next item in list and step on. 
                        Also set ->prev item in next item
   LAST(x)              Move to end of list
   FREELIST(y,z)        Free list y of type z
   NEWLINE              Print a newline character ty stdout
   TOGGLE(x)            Toggle a flag
   RANGECHECK(x,y,z)    Return x constrained to range y to z
   TERMINATE(x)         Terminate a string at the first \n
   MAX(x,y)             max() as macro
   MIN(x,y)             min() as macro
   ABS(x,y)             abs() as macro
   UPPER(x)             Converts a string to upper case
   KILLLEADSPACES(x,y)  Makes x a pointer into string y after any spaces
                        or tabs.
   
****************************************************************************

   Revision History:
   =================
   V1.1     15.02.91    Moved PI definition to non-Amiga's only
   V1.2     21.03.91    Added RANGECHECK
   V1.3     06.09.91    Added DIST, DISTSQ and Vec3f
   V1.4     09.09.91    Fixed multi-command macros with {}
   V1.5     24.01.92    Fixed for 32 bit addresses and added malloc checks.
   V1.6     03.04.92    Small change to ALLOCNEXT and ALLOCNEXTPREV, so
                        will do a NEXT() even if malloc() fails.
   V1.7     06.05.92    Added TERMINATE()
   V1.8     06.07.92    Added MAX(), MIN() and ABS()
   V1.9     22.07.92    Fixed ABS()
   V1.10    28.09.92    Added TRUE & FALSE and UPPER()
   V1.11    03.11.92    Changed TOGGLE and newline is now upper case.   
   V1.12    16.11.92    Added KILLLEADSPACES()
   V1.13    18.11.92    Fixed UPPER() for MicrosoftC which returns strlen()
                        as unsigned
   V1.14    20.11.92    ABS() now uses 0 rather than 0.0, so we don't
			try to use floats with ints...
   V2.0     24.11.92	Removed all small letter macros

***************************************************************************/

/***************************** Maths macros *******************************/
#ifndef AMIGA
#ifndef PI
#define PI (4.0 * atan(1.0))
#endif
#endif  /* AMIGA */

#ifndef TRUE
#define TRUE  1
#define FALSE 0
#endif

#define RANGECHECK(x,y,z) ((x)<(y)) ? (y) : ((x)>(z)) ? (z) : (x)
typedef struct
{  double x, y, z;
}  Vec3f;
#define DISTSQ(a,b) (((a)->x - (b)->x) * ((a)->x - (b)->x) + \
                     ((a)->y - (b)->y) * ((a)->y - (b)->y) + \
                     ((a)->z - (b)->z) * ((a)->z - (b)->z))
#define DIST(a,b) sqrt(((a)->x - (b)->x) * ((a)->x - (b)->x) + \
                       ((a)->y - (b)->y) * ((a)->y - (b)->y) + \
                       ((a)->z - (b)->z) * ((a)->z - (b)->z))
#define ABS(x)   (((x)<0)   ? (-(x)) : (x))
#define MAX(a,b) (((a)>(b)) ? (a)    : (b))
#define MIN(a,b) (((a)<(b)) ? (a)    : (b))

/***************************** List macros ********************************/
#define INIT(x,y) { x=(y *)malloc(sizeof(y)); if(x != NULL) x->next = NULL; }
#define INITPREV(x,y) { x=(y *)malloc(sizeof(y));\
                        if(x != NULL) {x->next = NULL; x->prev = NULL;} }
#define NEXT(x) (x)=(x)->next
#define PREV(x) (x)=(x)->prev
#define ALLOCNEXT(x,y) { (x)->next=(y *)malloc(sizeof(y));\
                         if((x)->next != NULL) { (x)->next->next=NULL; }\
                         NEXT(x); }
#define ALLOCNEXTPREV(x,y) { (x)->next=(y *)malloc(sizeof(y));\
                             if((x)->next != NULL)\
                             { (x)->next->prev = (x); (x)->next->next=NULL; }\
                             NEXT(x);}
#define LAST(x)   while((x)->next != NULL) NEXT(x)
/* FREELIST takes 2 parameters:
   y: name of list
   z: type of list
*/
#define FREELIST(y,z)   while((y)!=NULL) \
                        {  z *q; \
                           q = (y)->next; \
                           free((char *)(y)); \
                           (y) = q; \
                        }
                        

/***************************** Misc. macros *******************************/
#define NEWLINE printf("\n")

#define TOGGLE(x) (x) = (x) ? FALSE : TRUE

#define TERMINATE(x) {  int j;               \
                        for(j=0; x[j]; j++)  \
                        {  if(x[j] == '\n')  \
                           {  x[j] = '\0';   \
                              break;         \
                     }  }  }
#define UPPER(x) {  int i; \
                    for(i=0; i<(int)strlen(x) && x[i]; i++) \
                       x[i] = (char)toupper(x[i]);          \
                 }
#define KILLLEADSPACES(y,x)                           \
                 {  for((y)=(x); *(y) == ' ' || *(y) == '\t'; (y)++) ; }

