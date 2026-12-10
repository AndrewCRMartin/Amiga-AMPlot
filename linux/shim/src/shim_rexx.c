/* ARexx for the shim: there is no ARexx on Linux.
 *
 * rexxsyslib.library does not open (shim_exec.c), as on an Amiga
 * without ARexx: RxilInit() and so SetupREXX() fail, and the program
 * greys out its ARexx menu items itself (AMPlot: the Rexx menu and
 * Fit/Rexx fit). Anything that still tries to run a macro (an AMPlot
 * data file's REXXFIT command, say) reaches RxilLaunch(), which puts
 * up a requester saying ARexx is not available, and returns failure.
 *
 * The Rxil core (only its shell and the "fix" files are in
 * routines/Rexx/; the rest was the 68000 rxil.lib) is reduced to
 * that: no macro is ever launched and no
 * other process can find our ports (shim CreatePort() ports are not
 * public), so no ARexx message ever arrives, nothing is ever pending or
 * returned, and the rest are no-ops. The rexxsyslib functions Rxil
 * calls, amiga.lib's SetRexxVar(), exec's FindPort() and SAS/C's
 * stcu_d()/stcul_d() are here too.
 */
#include <stdio.h>
#include <string.h>
#include <proto/exec.h>
#include <proto/intuition.h>
#include <exec/memory.h>

/* rxil.h declares RxilCleanup(struct RexxDef *) with a tag it never
 * defines (it means struct RxilDef). Declared here first, the tag has
 * file scope, so the definition below matches the prototype. */
struct RexxDef;
#define NO_PRAGMAS
#include "../../../routines/Rexx/rxil.h"

/* Result of a refused launch: what ARexx itself returns for a fatal
 * error. Callers only test it for non-zero. */
#define SHIM_REXX_UNAVAILABLE RC_FATAL

/* ------------------------------------------------------------------ */
/* The requester                                                       */
/* ------------------------------------------------------------------ */
static void not_available(const char *what, const char *name)
{
   struct IntuiText line[3], ok;
   char   namebuf[80];
   int    i, n = 2;

   snprintf(namebuf, sizeof(namebuf), "%s", name ? name : "");
   memset(line, 0, sizeof(line));
   memset(&ok, 0, sizeof(ok));
   line[0].IText = (STRPTR)"ARexx is not available on this system,";
   line[1].IText = (STRPTR)what;
   if(namebuf[0])
   {
      line[2].IText = (STRPTR)namebuf;
      n = 3;
   }
   for(i = 0; i < n; i++)
   {
      line[i].FrontPen = AUTOFRONTPEN;
      line[i].BackPen  = AUTOBACKPEN;
      line[i].DrawMode = AUTODRAWMODE;
      line[i].LeftEdge = AUTOLEFTEDGE;
      line[i].TopEdge  = (WORD)(AUTOTOPEDGE + 10 * i);
      line[i].NextText = (i + 1 < n) ? &line[i + 1] : NULL;
   }
   ok = line[0];
   ok.TopEdge  = AUTOTOPEDGE;
   ok.IText    = (STRPTR)"OK";
   ok.NextText = NULL;

   /* No window: the requester opens on the front screen. */
   AutoRequest(NULL, &line[0], NULL, &ok, 0, 0, 320, 80);
}

/* ------------------------------------------------------------------ */
/* Rxil core                                                           */
/* ------------------------------------------------------------------ */
struct RxilInvocation *RxilCreateRxi(char *name, ULONG type)
{
   struct RxilInvocation *rxi;

   rxi = AllocMem(sizeof(struct RxilInvocation), MEMF_PUBLIC | MEMF_CLEAR);
   if(rxi == NULL) return(NULL);
   rxi->State = RXIL_STATE_AVAILABLE;
   rxi->Type  = type;
   rxi->Name  = name;
   if(global_rdef)
   {
      rxi->IHostPort = global_rdef->HostPort;
      rxi->FileExt   = global_rdef->Extension;
      rxi->Console   = global_rdef->Console;
      rxi->CommAddr  = global_rdef->PortName;
   }
   return(rxi);
}

void RxilDeleteRxi(struct RxilInvocation *rxi)
{
   if(rxi) FreeMem(rxi, sizeof(struct RxilInvocation));
}

/* The one call a user's action reaches: running a macro or function. */
LONG RxilLaunch(struct RxilInvocation *rxi)
{
   if(rxi && rxi->Type == RXFUNC)
      not_available("so this ARexx function cannot be run:",
                    rxi->Name);
   else
      not_available("so this ARexx macro cannot be run:",
                    rxi ? rxi->Name : NULL);
   return(SHIM_REXX_UNAVAILABLE);
}

/* Nothing is ever launched, so nothing is pending, returned or to be
 * cancelled. */
struct RxilInvocation *RxilGetReturn(void) { return(NULL); }
BOOL RxilPending(void)                     { return(FALSE); }
BOOL RxilCheckCancel(void)                 { return(FALSE); }
void RxilCancel(void)                      { }
void RxilEndCancel(void)                   { }

void RxilCleanupReturn(struct RxilInvocation *rxi)
{
   if(rxi) rxi->State = RXIL_STATE_AVAILABLE;
}

/* Only reached for a message received from ARexx, and none arrives. */
void RxilCheckResult(struct RexxMsg *rexxmsg) { (void)rexxmsg; }
void RxilDispatch(struct RexxMsg *rexxmsg, char *cmd)
{
   (void)rexxmsg; (void)cmd;
}

/* Rxil makes its ports with CreatePort(); the shim keeps no public port
 * list, so there is nothing to remove them from. */
void RxilDeletePort(struct MsgPort *port)
{
   struct Message *msg;

   if(port == NULL) return;
   while((msg = GetMsg(port)) != NULL) ReplyMsg(msg);
   DeletePort(port);
}

/* Undo RxilInit() (routines/Rexx/rxil_fix/init.c). */
void RxilCleanup(struct RexxDef *def)
{
   struct RxilDef *rdef = (struct RxilDef *)def;

   if(rdef == NULL) return;
   if(rdef->PublicPort) RxilDeletePort(rdef->PublicPort);
   if(rdef->SecretPort) RxilDeletePort(rdef->SecretPort);
   if(RexxSysBase)
   {
      CloseLibrary((struct Library *)RexxSysBase);
      RexxSysBase = NULL;
   }
   FreeMem(rdef, sizeof(struct RxilDef));
}

/* ------------------------------------------------------------------ */
/* rexxsyslib.library and amiga.lib                                    */
/* ------------------------------------------------------------------ */
LONG IsRexxMsg(struct RexxMsg *msg)
{
   (void)msg;
   return(FALSE);                /* no message comes from ARexx */
}

LONG ErrorMsg(ULONG code, struct RexxArg **errmsg)
{
   (void)code;
   if(errmsg) *errmsg = NULL;
   return(FALSE);                /* no error text */
}

/* 10: "message not from ARexx", the error amiga.lib returns for that. */
LONG SetRexxVar(struct Message *message, STRPTR varName, STRPTR value,
                LONG length)
{
   (void)message; (void)varName; (void)value; (void)length;
   return(10);
}

/* ------------------------------------------------------------------ */
/* exec and the SAS/C library                                          */
/* ------------------------------------------------------------------ */
/* No port is public in the shim (see CreatePort()), so no name is
 * found: Rxil then takes the first instance name, "AMPlot.1". */
struct MsgPort *FindPort(CONST_STRPTR name)
{
   (void)name;
   return(NULL);
}

/* Unsigned to decimal string; returns the number of characters. The
 * caller's buffer must hold them: 10 for an int, 20 for a 64-bit long
 * (Rxil passes FindTask(NULL) here, into a 24-byte buffer). */
int stcu_d(char *out, unsigned int value)
{
   return(sprintf(out, "%u", value));
}

int stcul_d(char *out, unsigned long value)
{
   return(sprintf(out, "%lu", value));
}
