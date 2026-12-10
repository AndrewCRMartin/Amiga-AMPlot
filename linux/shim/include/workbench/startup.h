/* Shim <workbench/startup.h>: the Workbench startup message. AMPlot
 * reads WBenchMsg->sm_ArgList->wa_Name (current/main.c:1030); it
 * declares the WBenchMsg variable itself. */
#ifndef WORKBENCH_STARTUP_H
#define WORKBENCH_STARTUP_H
#include <exec/types.h>
#include <exec/ports.h>

struct WBArg {
   BPTR    wa_Lock;           /* lock on the directory                  */
   BYTE   *wa_Name;           /* name relative to that lock             */
};

struct WBStartup {
   struct Message  sm_Message;
   struct MsgPort *sm_Process;
   BPTR            sm_Segment;
   LONG            sm_NumArgs;
   char           *sm_ToolWindow;
   struct WBArg   *sm_ArgList;
};
#endif /* WORKBENCH_STARTUP_H */
