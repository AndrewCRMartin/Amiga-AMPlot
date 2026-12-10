/* Shim <devices/console.h>: console.device commands (NDK values).
 * current/messages.c opens "console.device" on a window and writes to
 * it with CMD_WRITE. */
#ifndef DEVICES_CONSOLE_H
#define DEVICES_CONSOLE_H
#include <exec/io.h>

#define CD_ASKKEYMAP         (CMD_NONSTD+0)
#define CD_SETKEYMAP         (CMD_NONSTD+1)
#define CD_ASKDEFAULTKEYMAP  (CMD_NONSTD+2)
#define CD_SETDEFAULTKEYMAP  (CMD_NONSTD+3)

#define CONU_LIBRARY   -1
#define CONU_STANDARD   0
#define CONU_CHARMAP    1
#define CONU_SNIPMAP    3

#define CONFLAG_DEFAULT          0
#define CONFLAG_NODRAW_ON_NEWSIZE 1
#endif /* DEVICES_CONSOLE_H */
