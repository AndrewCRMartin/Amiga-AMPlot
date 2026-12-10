#define MYIO_MAXBUFF 80
#include <dos/dos.h>


typedef struct
{
   int   firstcall,
         ngot,
         bufptr;
   char  buffer[MYIO_MAXBUFF];
}  IOBUFF;

/* Prototypes
*/
mygets(struct FileHandle *file,
       char              *string,
       int               maxl)
;
mygetsbuff(struct   FileHandle *file,
           char                *string,
           int                 maxl,
           IOBUFF              *iobuff)
;
myputs(struct FileHandle *file,
       char              *string)
;
