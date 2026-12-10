/* timer.device on POSIX: see <devices/timer.h> and <clib/timer_protos.h>.
 *
 * Time        The system time (GetSysTime, TR_GETSYSTIME) is
 *             clock_gettime(CLOCK_MONOTONIC): it counts from an arbitrary
 *             start (usually boot), never jumps, and is for measuring
 *             time, not for dates (use time() or dos DateStamp for those).
 *             TR_SETSYSTIME moves it for this program only. The E-clock
 *             (ReadEClock, UNIT_ECLOCK, UNIT_WAITECLOCK) counts the same
 *             time at 709379 Hz, a PAL Amiga's.
 * Waiting     TR_ADDREQUEST through DoIO() sleeps in the calling thread
 *             with SDL_Delay(), as dos Delay() does. Through SendIO() it
 *             goes to a timer thread, which replies to the request's port
 *             when it is due (in order of due time); AbortIO() replies at
 *             once with IOERR_ABORTED. UNIT_MICROHZ and UNIT_VBLANK both
 *             wait for tr_time to the microsecond (the Amiga rounds
 *             UNIT_VBLANK up to whole frames); UNIT_WAITUNTIL waits until
 *             the system time reaches tr_time.
 *
 * TimerBase is defined (weakly), but nothing here needs it set. */
#include <errno.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <SDL.h>
#include <proto/exec.h>
#include <proto/timer.h>
#include "shim_device.h"

#define ECLOCK_HZ 709379u

__attribute__((weak)) struct Device *TimerBase = NULL;

static pthread_mutex_t timer_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t  timer_cond;
static pthread_once_t  timer_once = PTHREAD_ONCE_INIT;
static int64_t         sys_offset = 0;     /* systime - monotonic, us */

/* Requests sent with SendIO, earliest first (guarded by timer_lock) */
struct Pending {
   struct Pending   *next;
   struct IORequest *io;
   uint64_t          due;                  /* monotonic, us */
};
static struct Pending *pending = NULL;

static struct Unit units[UNIT_WAITECLOCK + 1];

/* ---------------------------------------------------------------- */
/* Clocks                                                            */
/* ---------------------------------------------------------------- */
static uint64_t mono_us(void)
{
   struct timespec ts;
   clock_gettime(CLOCK_MONOTONIC, &ts);
   return((uint64_t)ts.tv_sec * 1000000u + (uint64_t)ts.tv_nsec / 1000u);
}

static uint64_t tv_us(const struct timeval *tv)
{
   return((uint64_t)tv->tv_secs * 1000000u + tv->tv_micro);
}

static void us_tv(uint64_t us, struct timeval *tv)
{
   tv->tv_secs  = (ULONG)(us / 1000000u);
   tv->tv_micro = (ULONG)(us % 1000000u);
}

static int64_t offset(void)
{
   int64_t o;
   pthread_mutex_lock(&timer_lock);
   o = sys_offset;
   pthread_mutex_unlock(&timer_lock);
   return(o);
}

static uint64_t ticks_us(uint64_t ticks)          /* E-clock ticks to us */
{
   return(ticks / ECLOCK_HZ * 1000000u +
          ticks % ECLOCK_HZ * 1000000u / ECLOCK_HZ);
}

static uint64_t eclock_now(void)
{
   uint64_t us = mono_us();
   return(us / 1000000u * ECLOCK_HZ + us % 1000000u * ECLOCK_HZ / 1000000u);
}

void GetSysTime(struct timeval *dest)
{
   if(dest) us_tv((uint64_t)((int64_t)mono_us() + offset()), dest);
}

ULONG ReadEClock(struct EClockVal *dest)
{
   uint64_t t = eclock_now();
   if(dest)
   {
      dest->ev_hi = (ULONG)(t >> 32);
      dest->ev_lo = (ULONG)t;
   }
   return(ECLOCK_HZ);
}

/* dest = dest + src, dest - src; tv_micro may start out of range */
void AddTime(struct timeval *dest, struct timeval *src)
{
   dest->tv_micro += src->tv_micro;
   dest->tv_secs  += src->tv_secs + dest->tv_micro / 1000000u;
   dest->tv_micro %= 1000000u;
}

void SubTime(struct timeval *dest, struct timeval *src)
{
   ULONG sm = src->tv_micro % 1000000u, ss = src->tv_secs +
                                              src->tv_micro / 1000000u;
   dest->tv_secs += dest->tv_micro / 1000000u;
   dest->tv_micro %= 1000000u;
   if(dest->tv_micro < sm) { dest->tv_micro += 1000000u; dest->tv_secs--; }
   dest->tv_micro -= sm;
   dest->tv_secs  -= ss;
}

/* 0 if equal, -1 if dest is later than src, 1 if earlier */
LONG CmpTime(struct timeval *dest, struct timeval *src)
{
   uint64_t d = tv_us(dest), s = tv_us(src);
   return(d == s ? 0 : d > s ? -1 : 1);
}

/* ---------------------------------------------------------------- */
/* The timer thread                                                  */
/* ---------------------------------------------------------------- */
static void *timer_thread(void *arg)
{
   (void)arg;
   pthread_mutex_lock(&timer_lock);
   for(;;)
   {
      uint64_t now;
      if(!pending)
      {
         pthread_cond_wait(&timer_cond, &timer_lock);
         continue;
      }
      now = mono_us();
      if(pending->due <= now)
      {
         struct Pending   *p  = pending;
         struct IORequest *io = p->io;
         pending = p->next;
         free(p);
         pthread_mutex_unlock(&timer_lock);
         io->io_Error = 0;
         shim_io_done(io);
         pthread_mutex_lock(&timer_lock);
      }
      else
      {
         struct timespec ts;
         ts.tv_sec  = (time_t)(pending->due / 1000000u);
         ts.tv_nsec = (long)(pending->due % 1000000u) * 1000L;
         pthread_cond_timedwait(&timer_cond, &timer_lock, &ts);
      }
   }
   return(NULL);
}

static void timer_start(void)
{
   pthread_condattr_t ca;
   pthread_attr_t     ta;
   pthread_t          th;
   pthread_condattr_init(&ca);
   pthread_condattr_setclock(&ca, CLOCK_MONOTONIC);
   pthread_cond_init(&timer_cond, &ca);
   pthread_condattr_destroy(&ca);
   pthread_attr_init(&ta);
   pthread_attr_setdetachstate(&ta, PTHREAD_CREATE_DETACHED);
   if(pthread_create(&th, &ta, timer_thread, NULL))
      fprintf(stderr, "amigashim: cannot start timer.device's thread\n");
   pthread_attr_destroy(&ta);
}

/* ---------------------------------------------------------------- */
/* The device                                                        */
/* ---------------------------------------------------------------- */
static BYTE timer_open(ULONG unit, struct IORequest *io, ULONG flags)
{
   (void)flags;
   if(unit >= sizeof(units) / sizeof(units[0])) return(IOERR_OPENFAIL);
   pthread_once(&timer_once, timer_start);
   io->io_Unit = &units[unit];
   return(0);
}

/* When a TR_ADDREQUEST is due, monotonic us */
static uint64_t due_time(struct timerequest *tr)
{
   int unit = (int)(tr->tr_node.io_Unit - units);
   uint64_t e = ((uint64_t)tr->tr_time.tv_secs << 32) | tr->tr_time.tv_micro;
   int64_t  t;
   switch(unit)
   {
   case UNIT_ECLOCK:     return(mono_us() + ticks_us(e));
   case UNIT_WAITECLOCK: return(ticks_us(e));
   case UNIT_WAITUNTIL:
      t = (int64_t)tv_us(&tr->tr_time) - offset();
      return(t < 0 ? 0 : (uint64_t)t);
   default:              return(mono_us() + tv_us(&tr->tr_time));
   }
}

static void timer_begin(struct IORequest *io)
{
   struct timerequest *tr = (struct timerequest *)io;
   uint64_t due, now;

   io->io_Error = 0;
   switch(io->io_Command)
   {
   case TR_GETSYSTIME:
      GetSysTime(&tr->tr_time);
      break;
   case TR_SETSYSTIME:
      pthread_mutex_lock(&timer_lock);
      sys_offset = (int64_t)tv_us(&tr->tr_time) - (int64_t)mono_us();
      pthread_mutex_unlock(&timer_lock);
      break;
   case TR_ADDREQUEST:
      due = due_time(tr);
      if(io->io_Flags & IOF_QUICK)            /* DoIO: wait here */
      {
         while((now = mono_us()) < due)
            SDL_Delay((Uint32)((due - now + 999) / 1000));
         break;
      }
      {
         struct Pending *p = malloc(sizeof(*p)), **pp;
         if(!p) { io->io_Error = IOERR_UNITBUSY; break; }
         p->io = io; p->due = due;
         pthread_mutex_lock(&timer_lock);
         for(pp = &pending; *pp && (*pp)->due <= due; pp = &(*pp)->next)
            ;
         p->next = *pp;
         *pp = p;
         pthread_cond_signal(&timer_cond);
         pthread_mutex_unlock(&timer_lock);
         return;                              /* replied when due */
      }
   default:
      io->io_Error = IOERR_NOCMD;
      break;
   }
   shim_io_done(io);
}

static void timer_abort(struct IORequest *io)
{
   struct Pending **pp, *p = NULL;
   pthread_mutex_lock(&timer_lock);
   for(pp = &pending; *pp; pp = &(*pp)->next)
      if((*pp)->io == io) { p = *pp; *pp = p->next; break; }
   pthread_mutex_unlock(&timer_lock);
   if(!p) return;                             /* already done */
   free(p);
   io->io_Error = IOERR_ABORTED;
   shim_io_done(io);
}

const struct ShimDeviceOps shim_timer_device = {
   TIMERNAME, timer_open, NULL, timer_begin, timer_abort
};
