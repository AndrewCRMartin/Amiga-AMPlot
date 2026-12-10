/* Shim <exec/devices.h>: device and unit bases. The shim provides
 * timer.device only (see <devices/timer.h>); OpenDevice() of any other
 * name fails with IOERR_OPENFAIL. */
#ifndef EXEC_DEVICES_H
#define EXEC_DEVICES_H
#include <exec/libraries.h>
#include <exec/ports.h>

struct Device {
   struct Library dd_Library;
};

struct Unit {
   struct MsgPort unit_MsgPort;
   UBYTE          unit_flags;
   UBYTE          unit_pad;
   UWORD          unit_OpenCnt;
};
#define UNITF_ACTIVE 1
#define UNITF_INTASK 2
#endif
