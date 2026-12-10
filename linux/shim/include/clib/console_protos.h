/* Shim <clib/console_protos.h>: console.device library-style calls.
 * AMPlot includes <proto/console.h> but calls neither. */
#ifndef CLIB_CONSOLE_PROTOS_H
#define CLIB_CONSOLE_PROTOS_H
#include <exec/types.h>

struct InputEvent;            /* devices/inputevent.h: not provided     */
struct KeyMap;                /* devices/keymap.h: not provided         */

struct InputEvent *CDInputHandler(struct InputEvent *events,
                                  APTR consoleDevice);
LONG  RawKeyConvert(struct InputEvent *events, STRPTR buffer,
                    LONG length, struct KeyMap *keyMap);
#endif
