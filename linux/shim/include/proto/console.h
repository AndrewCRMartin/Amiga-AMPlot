/* Shim <proto/console.h>. The NDK's ConsoleDevice base (struct Device *)
 * is declared extern only. */
#ifndef PROTO_CONSOLE_H
#define PROTO_CONSOLE_H
#include <clib/console_protos.h>
#include <devices/console.h>
struct Device;
extern struct Device *ConsoleDevice;
#endif
