/* Shim <dos/dos.h>: AmigaDOS constants. */
#ifndef DOS_DOS_H
#define DOS_DOS_H
#include <exec/types.h>

/* Open() access modes */
#define MODE_OLDFILE    1005L   /* existing file, read  (host: "rb")  */
#define MODE_NEWFILE    1006L   /* new/truncated, write (host: "wb")  */
#define MODE_READWRITE  1004L   /* read/write, create   (host: "r+b") */

/* Lock() modes */
#define SHARED_LOCK     -2L
#define ACCESS_READ     -2L
#define EXCLUSIVE_LOCK  -1L
#define ACCESS_WRITE    -1L

/* Seek() modes */
#define OFFSET_BEGINNING  -1L
#define OFFSET_CURRENT     0L
#define OFFSET_END         1L

#define DOSTRUE   (-1L)
#define DOSFALSE  (0L)

/* Dates: days since 1 January 1978, minutes past midnight, ticks
 * (1/50 s) past the minute; local time, like the Amiga clock. */
struct DateStamp {
   LONG ds_Days;
   LONG ds_Minute;
   LONG ds_Tick;
};

/* Examine()/ExNext() results (NDK layout) */
struct FileInfoBlock {
   LONG             fib_DiskKey;
   LONG             fib_DirEntryType; /* < 0: file, > 0: directory          */
   char             fib_FileName[108];
   LONG             fib_Protection;   /* FIBF_* below                       */
   LONG             fib_EntryType;
   LONG             fib_Size;         /* bytes                              */
   LONG             fib_NumBlocks;
   struct DateStamp fib_Date;
   char             fib_Comment[80];
   UWORD            fib_OwnerUID;
   UWORD            fib_OwnerGID;
   char             fib_Reserved[32];
};

/* fib_DirEntryType / fib_EntryType */
#define ST_ROOT       1
#define ST_USERDIR    2
#define ST_SOFTLINK   3
#define ST_LINKDIR    4
#define ST_FILE      -3
#define ST_LINKFILE  -4

/* fib_Protection. The owner RWED bits are 0 == allowed; the group and
 * other RWED bits are 0 == NOT allowed. */
#define FIBB_OTR_READ     15
#define FIBB_OTR_WRITE    14
#define FIBB_OTR_EXECUTE  13
#define FIBB_OTR_DELETE   12
#define FIBB_GRP_READ     11
#define FIBB_GRP_WRITE    10
#define FIBB_GRP_EXECUTE   9
#define FIBB_GRP_DELETE    8
#define FIBB_SCRIPT        6
#define FIBB_PURE          5
#define FIBB_ARCHIVE       4
#define FIBB_READ          3
#define FIBB_WRITE         2
#define FIBB_EXECUTE       1
#define FIBB_DELETE        0
#define FIBF_OTR_READ     (1L<<FIBB_OTR_READ)
#define FIBF_OTR_WRITE    (1L<<FIBB_OTR_WRITE)
#define FIBF_OTR_EXECUTE  (1L<<FIBB_OTR_EXECUTE)
#define FIBF_OTR_DELETE   (1L<<FIBB_OTR_DELETE)
#define FIBF_GRP_READ     (1L<<FIBB_GRP_READ)
#define FIBF_GRP_WRITE    (1L<<FIBB_GRP_WRITE)
#define FIBF_GRP_EXECUTE  (1L<<FIBB_GRP_EXECUTE)
#define FIBF_GRP_DELETE   (1L<<FIBB_GRP_DELETE)
#define FIBF_SCRIPT       (1L<<FIBB_SCRIPT)
#define FIBF_PURE         (1L<<FIBB_PURE)
#define FIBF_ARCHIVE      (1L<<FIBB_ARCHIVE)
#define FIBF_READ         (1L<<FIBB_READ)
#define FIBF_WRITE        (1L<<FIBB_WRITE)
#define FIBF_EXECUTE      (1L<<FIBB_EXECUTE)
#define FIBF_DELETE       (1L<<FIBB_DELETE)

/* Delay() ticks */
#define TICKS_PER_SECOND  50

/* Break signals (Ctrl-C .. Ctrl-F) */
#define SIGBREAKB_CTRL_C  12
#define SIGBREAKB_CTRL_D  13
#define SIGBREAKB_CTRL_E  14
#define SIGBREAKB_CTRL_F  15
#define SIGBREAKF_CTRL_C  (1L<<12)
#define SIGBREAKF_CTRL_D  (1L<<13)
#define SIGBREAKF_CTRL_E  (1L<<14)
#define SIGBREAKF_CTRL_F  (1L<<15)

/* IoErr() codes (the subset the shim maps errno values onto) */
#define ERROR_NO_FREE_STORE           103
#define ERROR_TASK_TABLE_FULL         105
#define ERROR_BAD_TEMPLATE            114
#define ERROR_REQUIRED_ARG_MISSING    116
#define ERROR_LINE_TOO_LONG           120
#define ERROR_FILE_NOT_OBJECT         121
#define ERROR_OBJECT_IN_USE           202
#define ERROR_OBJECT_EXISTS           203
#define ERROR_DIR_NOT_FOUND           204
#define ERROR_OBJECT_NOT_FOUND        205
#define ERROR_BAD_STREAM_NAME         206
#define ERROR_OBJECT_TOO_LARGE        207
#define ERROR_ACTION_NOT_KNOWN        209
#define ERROR_INVALID_COMPONENT_NAME  210
#define ERROR_INVALID_LOCK            211
#define ERROR_OBJECT_WRONG_TYPE       212
#define ERROR_DISK_NOT_VALIDATED      213
#define ERROR_DISK_WRITE_PROTECTED    214
#define ERROR_RENAME_ACROSS_DEVICES   215
#define ERROR_DIRECTORY_NOT_EMPTY     216
#define ERROR_TOO_MANY_LEVELS         217
#define ERROR_DEVICE_NOT_MOUNTED      218
#define ERROR_SEEK_ERROR              219
#define ERROR_COMMENT_TOO_BIG         220
#define ERROR_DISK_FULL               221
#define ERROR_DELETE_PROTECTED        222
#define ERROR_WRITE_PROTECTED         223
#define ERROR_READ_PROTECTED          224
#define ERROR_NOT_A_DOS_DISK          225
#define ERROR_NO_DISK                 226
#define ERROR_NO_MORE_ENTRIES         232
#endif /* DOS_DOS_H */
