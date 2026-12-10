/* Shim <devices/timer.h>: timer.device (linux/shim/src/shim_timer.c).
 *
 * The Amiga's struct timeval (tv_secs, tv_micro) is not POSIX's (tv_sec,
 * tv_usec). This header includes <sys/time.h> first, then renames the
 * Amiga one: in code that includes it, "struct timeval" is the Amiga
 * structure (really struct timeval_amiga). POSIX calls taking a struct
 * timeval cannot be used in the same file. */
#ifndef DEVICES_TIMER_H
#define DEVICES_TIMER_H
#include <exec/types.h>
#include <exec/io.h>
#include <exec/devices.h>
#include <exec/errors.h>
#include <sys/time.h>

#define UNIT_MICROHZ    0
#define UNIT_VBLANK     1
#define UNIT_ECLOCK     2
#define UNIT_WAITUNTIL  3
#define UNIT_WAITECLOCK 4

#define TIMERNAME       "timer.device"

#define timeval timeval_amiga
struct timeval {
   ULONG tv_secs;
   ULONG tv_micro;
};

struct EClockVal {
   ULONG ev_hi;
   ULONG ev_lo;
};

struct timerequest {
   struct IORequest tr_node;
   struct timeval   tr_time;
};

#define TR_ADDREQUEST   CMD_NONSTD
#define TR_GETSYSTIME   (CMD_NONSTD + 1)
#define TR_SETSYSTIME   (CMD_NONSTD + 2)
#endif
