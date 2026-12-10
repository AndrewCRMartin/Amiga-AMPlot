/* Devices inside the shim: what exec's OpenDevice()/DoIO()/SendIO()...
 * (shim_exec.c) need from each one. Nothing in the original sources
 * includes this. */
#ifndef SHIM_DEVICE_H
#define SHIM_DEVICE_H
#include <proto/exec.h>

struct ShimDeviceOps {
   const char *name;
   /* Set io_Unit; return 0 or an IOERR_ code */
   BYTE (*open)(ULONG unit, struct IORequest *io, ULONG flags);
   void (*close)(struct IORequest *io);
   /* Start io_Command. Done at once: leave IOF_QUICK as it is and call
    * shim_io_done(). Done later: clear IOF_QUICK, and call shim_io_done()
    * when it is. */
   void (*begin)(struct IORequest *io);
   void (*abort)(struct IORequest *io);  /* finish it early, if running */
};

/* A request has finished: replied to its port unless done quickly */
void shim_io_done(struct IORequest *io);

extern const struct ShimDeviceOps shim_timer_device;  /* shim_timer.c */
extern const struct ShimDeviceOps shim_console_device; /* shim_console.c */
#endif
