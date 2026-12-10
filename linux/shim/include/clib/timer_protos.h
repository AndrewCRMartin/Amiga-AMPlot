/* Shim <clib/timer_protos.h>: timer.device's library calls, NDK
 * signatures (linux/shim/src/shim_timer.c). TimerBase need not be set. */
#ifndef CLIB_TIMER_PROTOS_H
#define CLIB_TIMER_PROTOS_H
#include <devices/timer.h>

void  AddTime(struct timeval *dest, struct timeval *src);
void  SubTime(struct timeval *dest, struct timeval *src);
LONG  CmpTime(struct timeval *dest, struct timeval *src);
ULONG ReadEClock(struct EClockVal *dest);
void  GetSysTime(struct timeval *dest);
#endif
