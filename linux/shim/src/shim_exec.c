/* exec.library on POSIX: see <clib/exec_protos.h>.
 *
 * Libraries   OpenLibrary() hands out one shared, zeroed base per library
 *             the shim provides (GfxBase, IntuitionBase, ...), counted by
 *             lib_OpenCnt. Failures are always reported ("LIB: ..." on
 *             stderr); successful opens and closes only if the
 *             environment variable AMIGA_LIBTRACE is set (not "0",
 *             "no" or "off").
 *             Any other library gives NULL, as on the Amiga, so callers'
 *             fallback paths run (MoG copes without asl.library).
 *             lib_Version is 40 (OS 3.1), or the version asked for if that
 *             is higher (logged as "version faked").
 * Memory      malloc() with a 16-byte header recording the size, so
 *             FreeMem() can check the size it is given (a mismatch is a
 *             bug in the caller and is reported). MEMF_CHIP/FAST/PUBLIC
 *             mean nothing on Linux; MEMF_CLEAR zeroes.
 * Lists       The real Amiga algorithms (head/tail dummy nodes).
 * Tasks       Every POSIX thread is a Task, created on first use. Signal
 *             state is guarded by one mutex; Wait() sleeps on a condition
 *             variable, or calls the backend's wait hook (so the thread
 *             that owns the SDL window can pump events while it waits).
 * Ports       PutMsg/GetMsg/ReplyMsg/WaitPort with PA_SIGNAL semantics.
 *             AddPort/RemPort/FindPort keep the list of public ports;
 *             CreatePort() makes a named port public, as amiga.lib did.
 *             A program's ARexx port is also served to other
 *             processes, and FindPort() finds theirs, as proxies to
 *             which PutMsg() forwards ARexx messages (shim_rexx.c).
 * Devices     OpenDevice/DoIO/SendIO/CheckIO/WaitIO/AbortIO as on the
 *             Amiga, for the devices the shim has (timer.device:
 *             shim_timer.c; console.device, output only:
 *             shim_console.c); others fail to open with IOERR_OPENFAIL.
 *
 * Forbid()/Permit() take a separate recursive mutex. Unlike the Amiga,
 * Wait() inside Forbid() does not break the Forbid. */
#include <errno.h>
#include <stdarg.h>
#include <stdlib.h>
#include <strings.h>
#include <pthread.h>
#include <unistd.h>
#include <proto/exec.h>
#include <dos/dosextens.h>
#include <graphics/gfxbase.h>
#include <intuition/intuitionbase.h>
#include <rexx/rxslib.h>
#include "shim_backend.h"
#include "shim_device.h"
#include "shim_rexx.h"

#define SHIM_LIB_VERSION   40
#define SHIM_LIB_REVISION  1

/* ================================================================ */
/* Locking                                                           */
/* ================================================================ */
static pthread_mutex_t exec_lock   = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t  exec_cond   = PTHREAD_COND_INITIALIZER;
static pthread_mutex_t forbid_lock = PTHREAD_RECURSIVE_MUTEX_INITIALIZER_NP;

void Forbid(void) { pthread_mutex_lock(&forbid_lock); }
void Permit(void) { pthread_mutex_unlock(&forbid_lock); }

/* ================================================================ */
/* Lists                                                             */
/* ================================================================ */
void NewList(struct List *list)
{
   NEWLIST(list);
   list->lh_Type = NT_UNKNOWN;
}

void Insert(struct List *list, struct Node *node, struct Node *pred)
{
   if(!pred) pred = (struct Node *)&list->lh_Head;   /* at the head */
   node->ln_Succ = pred->ln_Succ;
   node->ln_Pred = pred;
   pred->ln_Succ->ln_Pred = node;
   pred->ln_Succ = node;
}

void AddHead(struct List *list, struct Node *node)
{
   Insert(list, node, NULL);
}

void AddTail(struct List *list, struct Node *node)
{
   Insert(list, node, list->lh_TailPred);
}

void Remove(struct Node *node)
{
   node->ln_Pred->ln_Succ = node->ln_Succ;
   node->ln_Succ->ln_Pred = node->ln_Pred;
}

struct Node *RemHead(struct List *list)
{
   struct Node *node = list->lh_Head;
   if(!node->ln_Succ) return(NULL);                  /* empty */
   Remove(node);
   return(node);
}

struct Node *RemTail(struct List *list)
{
   struct Node *node = list->lh_TailPred;
   if(!node->ln_Pred) return(NULL);                  /* empty */
   Remove(node);
   return(node);
}

/* Insert by priority: after every node of the same or higher ln_Pri. */
void Enqueue(struct List *list, struct Node *node)
{
   struct Node *next;
   for(next = list->lh_Head; next->ln_Succ; next = next->ln_Succ)
      if(next->ln_Pri < node->ln_Pri) break;
   Insert(list, node, next->ln_Pred);
}

struct Node *FindName(struct List *list, CONST_STRPTR name)
{
   struct Node *node;
   for(node = list->lh_Head; node->ln_Succ; node = node->ln_Succ)
      if(node->ln_Name && !strcmp(node->ln_Name, name)) return(node);
   return(NULL);
}

/* ================================================================ */
/* Memory                                                            */
/* ================================================================ */
/* 16 bytes keeps the caller's block 16-byte aligned, like malloc(). */
struct MemHeader16 {
   uint64_t magic;
   uint64_t size;
};
#define MAGIC_ALLOCMEM  UINT64_C(0x416c6c6f634d656d)   /* "AllocMem" */
#define MAGIC_ALLOCVEC  UINT64_C(0x416c6c6f63566563)   /* "AllocVec" */
#define MAGIC_FREED     UINT64_C(0x4672656564427974)   /* "FreedByt" */

static APTR shim_alloc(ULONG byteSize, ULONG requirements, uint64_t magic)
{
   struct MemHeader16 *h;
   if(byteSize == 0) return(NULL);                   /* as on the Amiga */
   h = (requirements & MEMF_CLEAR) ? calloc(1, sizeof(*h) + byteSize)
                                   : malloc(sizeof(*h) + byteSize);
   if(!h) return(NULL);
   h->magic = magic;
   h->size  = byteSize;
   return((APTR)(h + 1));
}

static struct MemHeader16 *shim_header(APTR block, uint64_t magic,
                                       const char *caller)
{
   struct MemHeader16 *h = (struct MemHeader16 *)block - 1;
   if(h->magic == magic) return(h);
   fprintf(stderr, "%s(%p): %s\n", caller, block,
           h->magic == MAGIC_FREED    ? "block already freed" :
           h->magic == MAGIC_ALLOCMEM ? "block came from AllocMem()" :
           h->magic == MAGIC_ALLOCVEC ? "block came from AllocVec()" :
                                        "not an exec memory block");
   abort();                       /* the Amiga would show a guru alert */
}

APTR AllocMem(ULONG byteSize, ULONG requirements)
{
   return(shim_alloc(byteSize, requirements, MAGIC_ALLOCMEM));
}

void FreeMem(APTR memoryBlock, ULONG byteSize)
{
   struct MemHeader16 *h;
   if(!memoryBlock) return;
   h = shim_header(memoryBlock, MAGIC_ALLOCMEM, "FreeMem");
   if(h->size != byteSize)
      fprintf(stderr, "FreeMem(%p): size %lu, but %lu were allocated\n",
              memoryBlock, (unsigned long)byteSize, (unsigned long)h->size);
   h->magic = MAGIC_FREED;
   free(h);
}

APTR AllocVec(ULONG byteSize, ULONG requirements)
{
   return(shim_alloc(byteSize, requirements, MAGIC_ALLOCVEC));
}

void FreeVec(APTR memoryBlock)
{
   struct MemHeader16 *h;
   if(!memoryBlock) return;
   h = shim_header(memoryBlock, MAGIC_ALLOCVEC, "FreeVec");
   h->magic = MAGIC_FREED;
   free(h);
}

ULONG AvailMem(ULONG requirements)
{
   long pages = sysconf(_SC_AVPHYS_PAGES), size = sysconf(_SC_PAGESIZE);
   double avail = (pages > 0 && size > 0) ? (double)pages * (double)size
                                          : 0.0;
   if(requirements & MEMF_CHIP) avail = 2.0 * 1024 * 1024; /* "2MB chip" */
   return(avail > 0x7FFFFFFF ? 0x7FFFFFFF : (ULONG)avail);
}

/* ================================================================ */
/* Tasks and signals                                                 */
/* ================================================================ */
static struct List     task_list;                   /* guarded by exec_lock */
static int             task_list_ready = 0;
static __thread struct Task *this_task = NULL;
static pthread_key_t   task_key;
static pthread_once_t  task_once = PTHREAD_ONCE_INIT;
static pthread_t       main_thread;
static int             main_thread_known = 0;

/* Backend wait hook (see shim_backend.h) */
static void          (*wait_hook)(void) = NULL;
static void          (*wake_hook)(void) = NULL;
static struct Task    *hook_task = NULL;
static void          (*poll_hook)(void) = NULL;

static void task_destroy(void *p)
{
   struct Task *t = p;
   pthread_mutex_lock(&exec_lock);
   Remove(&t->tc_Node);
   if(hook_task == t)
      hook_task = NULL, wait_hook = NULL, wake_hook = NULL, poll_hook = NULL;
   pthread_mutex_unlock(&exec_lock);
   free(t->tc_Node.ln_Name);
   free(t);
}

static void task_init_once(void)
{
   pthread_key_create(&task_key, task_destroy);
}

/* Record the thread that ran the first exec call (normally main()). */
static void note_main_thread(void)
{
   if(!main_thread_known)
   {
      main_thread = pthread_self();
      main_thread_known = 1;
   }
}

struct Task *FindTask(CONST_STRPTR name)
{
   struct Task *t;

   if(name)
   {
      pthread_mutex_lock(&exec_lock);
      t = task_list_ready ? (struct Task *)FindName(&task_list, name) : NULL;
      pthread_mutex_unlock(&exec_lock);
      return(t);
   }
   if(this_task) return(this_task);

   pthread_once(&task_once, task_init_once);
   /* Allocated as a struct Process, as programs on the Amiga are, so
      code that casts FindTask(NULL) to struct Process * and uses its
      fields (routines/GetAFile.c: pr_WindowPtr) stays in bounds.
      pr_Task is the first member, so t points at the whole thing and
      task_destroy()'s free(t) frees it. */
   if(!(t = calloc(1, sizeof(struct Process))))
   {
      fprintf(stderr, "FindTask: out of memory\n");
      abort();
   }
   t->tc_Node.ln_Type = NT_TASK;
   t->tc_State        = TS_RUN;
   t->tc_SigAlloc     = 0x0000FFFF;                 /* system signals */

   pthread_mutex_lock(&exec_lock);
   note_main_thread();
   if(pthread_equal(pthread_self(), main_thread))
      t->tc_Node.ln_Name = strdup(program_invocation_short_name);
   else
   {
      char name_buf[32];
      snprintf(name_buf, sizeof(name_buf), "thread %lu",
               (unsigned long)pthread_self());
      t->tc_Node.ln_Name = strdup(name_buf);
   }
   if(!task_list_ready) { NewList(&task_list); task_list_ready = 1; }
   AddTail(&task_list, &t->tc_Node);
   pthread_mutex_unlock(&exec_lock);

   /* The main thread's Task lives as long as the process. */
   if(!pthread_equal(pthread_self(), main_thread))
      pthread_setspecific(task_key, t);
   this_task = t;
   return(t);
}

BYTE AllocSignal(LONG signalNum)
{
   struct Task *t = FindTask(NULL);
   LONG b = -1;

   pthread_mutex_lock(&exec_lock);
   if(signalNum == -1)
   {
      for(b = 31; b >= 16; b--)
         if(!(t->tc_SigAlloc & (1UL << b))) break;
      if(b < 16) b = -1;
   }
   else if(signalNum >= 0 && signalNum <= 31 &&
           !(t->tc_SigAlloc & (1UL << signalNum)))
      b = signalNum;
   if(b >= 0)
   {
      t->tc_SigAlloc |=  ((ULONG)1 << b);
      t->tc_SigRecvd &= ~((ULONG)1 << b);
   }
   pthread_mutex_unlock(&exec_lock);
   return((BYTE)b);
}

void FreeSignal(LONG signalNum)
{
   struct Task *t = FindTask(NULL);
   if(signalNum < 0 || signalNum > 31) return;
   pthread_mutex_lock(&exec_lock);
   t->tc_SigAlloc &= ~((ULONG)1 << signalNum);
   pthread_mutex_unlock(&exec_lock);
}

ULONG SetSignal(ULONG newSignals, ULONG signalSet)
{
   struct Task *t = FindTask(NULL);
   ULONG old;
   pthread_mutex_lock(&exec_lock);
   old = t->tc_SigRecvd;
   t->tc_SigRecvd = (old & ~signalSet) | (newSignals & signalSet);
   pthread_mutex_unlock(&exec_lock);
   return(old);
}

/* Caller holds exec_lock. */
static void signal_locked(struct Task *task, ULONG signalSet)
{
   task->tc_SigRecvd |= signalSet;
   if(task->tc_State == TS_WAIT && (task->tc_SigRecvd & task->tc_SigWait))
   {
      pthread_cond_broadcast(&exec_cond);
      if(task == hook_task && wake_hook) wake_hook();
   }
}

void Signal(struct Task *task, ULONG signalSet)
{
   if(!task) return;
   pthread_mutex_lock(&exec_lock);
   signal_locked(task, signalSet);
   pthread_mutex_unlock(&exec_lock);
}

ULONG Wait(ULONG signalSet)
{
   struct Task *t = FindTask(NULL);
   ULONG got;

   /* On the Amiga Wait(0) never returns; here it returns 0 at once. */
   if(!signalSet) return(0);

   pthread_mutex_lock(&exec_lock);
   t->tc_SigWait = signalSet;
   t->tc_State   = TS_WAIT;
   while(!(t->tc_SigRecvd & signalSet))
   {
      if(wait_hook && t == hook_task)
      {
         void (*hook)(void) = wait_hook;
         pthread_mutex_unlock(&exec_lock);
         hook();                     /* e.g. pump SDL events briefly */
         pthread_mutex_lock(&exec_lock);
      }
      else
         pthread_cond_wait(&exec_cond, &exec_lock);
   }
   got = t->tc_SigRecvd & signalSet;
   t->tc_SigRecvd &= ~got;
   t->tc_SigWait   = 0;
   t->tc_State     = TS_RUN;
   pthread_mutex_unlock(&exec_lock);
   return(got);
}

void shim_exec_set_wait_hook(void (*hook)(void), void (*wake)(void))
{
   struct Task *t = FindTask(NULL);
   pthread_mutex_lock(&exec_lock);
   wait_hook = hook;
   wake_hook = wake;
   hook_task = hook ? t : NULL;
   pthread_mutex_unlock(&exec_lock);
}

void shim_exec_set_poll_hook(void (*hook)(void))
{
   pthread_mutex_lock(&exec_lock);
   poll_hook = hook;
   pthread_mutex_unlock(&exec_lock);
}

/* ================================================================ */
/* Message ports                                                     */
/* ================================================================ */
struct MsgPort *CreateMsgPort(void)
{
   struct MsgPort *port;
   BYTE sig = AllocSignal(-1);

   if(sig < 0) return(NULL);
   if(!(port = AllocMem(sizeof(*port), MEMF_PUBLIC|MEMF_CLEAR)))
   {
      FreeSignal(sig);
      return(NULL);
   }
   port->mp_Node.ln_Type = NT_MSGPORT;
   port->mp_Flags        = PA_SIGNAL;
   port->mp_SigBit       = (UBYTE)sig;
   port->mp_SigTask      = FindTask(NULL);
   NewList(&port->mp_MsgList);
   port->mp_MsgList.lh_Type = NT_MESSAGE;
   return(port);
}

void DeleteMsgPort(struct MsgPort *port)
{
   if(!port) return;
   FreeSignal(port->mp_SigBit);
   FreeMem(port, sizeof(*port));
}

/* Caller holds exec_lock. */
static void arrive_locked(struct MsgPort *port, struct Message *message)
{
   AddTail(&port->mp_MsgList, &message->mn_Node);
   if((port->mp_Flags & PF_ACTION) == PA_SIGNAL && port->mp_SigTask)
      signal_locked((struct Task *)port->mp_SigTask,
                    1UL << port->mp_SigBit);
}

void PutMsg(struct MsgPort *port, struct Message *message)
{
   if(port->mp_Node.ln_Type == SHIM_NT_REMOTEPORT)  /* another process's */
   {
      message->mn_Node.ln_Type = NT_MESSAGE;
      shim_rexx_remote_putmsg(port, message);
      return;
   }
   pthread_mutex_lock(&exec_lock);
   message->mn_Node.ln_Type = NT_MESSAGE;
   arrive_locked(port, message);
   pthread_mutex_unlock(&exec_lock);
}

struct Message *GetMsg(struct MsgPort *port)
{
   struct Message *message;
   void (*hook)(void) = NULL;
   pthread_mutex_lock(&exec_lock);
   message = (struct Message *)RemHead(&port->mp_MsgList);
   if(!message && poll_hook && hook_task && this_task == hook_task)
      hook = poll_hook;
   pthread_mutex_unlock(&exec_lock);
   if(hook)                  /* a program polling: let input arrive */
   {
      hook();
      pthread_mutex_lock(&exec_lock);
      message = (struct Message *)RemHead(&port->mp_MsgList);
      pthread_mutex_unlock(&exec_lock);
   }
   return(message);
}

void ReplyMsg(struct Message *message)
{
   if(!message) return;
   pthread_mutex_lock(&exec_lock);
   if(!message->mn_ReplyPort)
      message->mn_Node.ln_Type = NT_FREEMSG;
   else
   {
      message->mn_Node.ln_Type = NT_REPLYMSG;
      arrive_locked(message->mn_ReplyPort, message);
   }
   pthread_mutex_unlock(&exec_lock);
}

struct Message *WaitPort(struct MsgPort *port)
{
   struct Message *head;
   for(;;)
   {
      pthread_mutex_lock(&exec_lock);
      head = IsMsgPortEmpty(port) ? NULL
                                  : (struct Message *)port->mp_MsgList.lh_Head;
      pthread_mutex_unlock(&exec_lock);
      if(head) return(head);
      Wait(1UL << port->mp_SigBit);
   }
}

/* Public ports (guarded by exec_lock), in priority order. */
static struct List port_list;
static int         port_list_ready = 0;

void AddPort(struct MsgPort *port)
{
   if(!port) return;
   pthread_mutex_lock(&exec_lock);
   if(!port_list_ready) { NewList(&port_list); port_list_ready = 1; }
   Enqueue(&port_list, &port->mp_Node);
   pthread_mutex_unlock(&exec_lock);
}

void RemPort(struct MsgPort *port)
{
   if(!port) return;
   shim_rexx_port_removed(port);             /* no longer served */
   pthread_mutex_lock(&exec_lock);
   Remove(&port->mp_Node);
   port->mp_Node.ln_Succ = port->mp_Node.ln_Pred = NULL;
   pthread_mutex_unlock(&exec_lock);
}

/* A public port of this process, by exact name, or (nocase) by name
 * but for case. */
static struct MsgPort *find_local_port(const char *name, int nocase)
{
   struct Node *n;
   struct MsgPort *port = NULL;

   if(!name) return(NULL);
   pthread_mutex_lock(&exec_lock);
   if(port_list_ready)
      for(n = port_list.lh_Head; n->ln_Succ; n = n->ln_Succ)
         if(n->ln_Name && (nocase ? !strcasecmp(n->ln_Name, name)
                                  : !strcmp(n->ln_Name, name)))
         {
            port = (struct MsgPort *)n;
            break;
         }
   pthread_mutex_unlock(&exec_lock);
   return(port);
}

struct MsgPort *shim_find_local_port(const char *name)
{
   return(find_local_port(name, 0));
}

/* As on the Amiga, the name must match exactly. The port can go away
 * once the lock is released, as it can after Permit() on the Amiga.
 * A port of another process is found too, as a proxy (shim_rexx.c),
 * so that names stay unique across processes (Rxil's "AMPlot.n"). */
struct MsgPort *FindPort(CONST_STRPTR name)
{
   struct MsgPort *port = find_local_port(name, 0);
   if(!port && name) port = shim_rexx_remote_port(name, 0);
   return(port);
}

/* The public port of that name, or if there is none, one whose name is
 * the same but for case: an ARexx ADDRESS names a port as an unquoted
 * symbol, which Rexx upper-cases ("ADDRESS AMPlot.1" asks for
 * "AMPLOT.1"). This process's ports come first. */
struct MsgPort *shim_find_port_nocase(const char *name)
{
   struct MsgPort *port = FindPort(name);

   if(!port) port = find_local_port(name, 1);
   if(!port && name) port = shim_rexx_remote_port(name, 1);
   return(port);
}

/* ================================================================ */
/* Libraries                                                         */
/* amiga.lib's CreatePort/DeletePort. A named port is made public. */
struct MsgPort *CreatePort(CONST_STRPTR name, LONG pri)
{
   struct MsgPort *port = CreateMsgPort();
   if(port)
   {
      port->mp_Node.ln_Name = (char *)name;
      port->mp_Node.ln_Pri  = (BYTE)pri;
      if(name) AddPort(port);
   }
   return(port);
}

void DeletePort(struct MsgPort *port)
{
   if(!port) return;
   if(port->mp_Node.ln_Name && port->mp_Node.ln_Succ) RemPort(port);
   DeleteMsgPort(port);
}

/* ================================================================ */
/* Devices                                                           */
/* ================================================================ */
static const struct ShimDeviceOps *const devices[] = {
   &shim_timer_device, &shim_console_device
};
#define NDEVICES (sizeof(devices) / sizeof(devices[0]))
static struct Device device_base[NDEVICES];

static const struct ShimDeviceOps *ops_of(struct IORequest *io)
{
   size_t i;
   for(i = 0; io && i < NDEVICES; i++)
      if(io->io_Device == &device_base[i]) return(devices[i]);
   return(NULL);
}

BYTE OpenDevice(CONST_STRPTR devName, ULONG unitNumber,
                struct IORequest *ioRequest, ULONG flags)
{
   size_t i;
   if(!ioRequest) return(IOERR_OPENFAIL);
   ioRequest->io_Device = NULL;
   ioRequest->io_Unit   = NULL;
   for(i = 0; devName && i < NDEVICES; i++)
      if(!strcmp(devName, devices[i]->name))
      {
         BYTE err = devices[i]->open(unitNumber, ioRequest, flags);
         ioRequest->io_Error = err;
         if(err) return(err);
         pthread_mutex_lock(&exec_lock);
         device_base[i].dd_Library.lib_Node.ln_Type = NT_DEVICE;
         device_base[i].dd_Library.lib_Node.ln_Name = (char *)devices[i]->name;
         device_base[i].dd_Library.lib_Version  = SHIM_LIB_VERSION;
         device_base[i].dd_Library.lib_Revision = SHIM_LIB_REVISION;
         device_base[i].dd_Library.lib_OpenCnt++;
         pthread_mutex_unlock(&exec_lock);
         ioRequest->io_Device = &device_base[i];
         return(0);
      }
   ioRequest->io_Error = IOERR_OPENFAIL;
   return(IOERR_OPENFAIL);
}

void CloseDevice(struct IORequest *ioRequest)
{
   const struct ShimDeviceOps *ops = ops_of(ioRequest);
   if(!ops) return;
   if(ops->close) ops->close(ioRequest);
   pthread_mutex_lock(&exec_lock);
   if(ioRequest->io_Device->dd_Library.lib_OpenCnt)
      ioRequest->io_Device->dd_Library.lib_OpenCnt--;
   pthread_mutex_unlock(&exec_lock);
   ioRequest->io_Device = NULL;
   ioRequest->io_Unit   = NULL;
}

void shim_io_done(struct IORequest *io)
{
   if(!(io->io_Flags & IOF_QUICK)) ReplyMsg(&io->io_Message);
   else
   {
      pthread_mutex_lock(&exec_lock);
      io->io_Message.mn_Node.ln_Type = NT_REPLYMSG;
      pthread_mutex_unlock(&exec_lock);
   }
}

/* amiga.lib's BeginIO: the device's BEGINIO vector */
void BeginIO(struct IORequest *ioRequest)
{
   const struct ShimDeviceOps *ops = ops_of(ioRequest);
   pthread_mutex_lock(&exec_lock);
   ioRequest->io_Message.mn_Node.ln_Type = NT_MESSAGE;      /* running */
   pthread_mutex_unlock(&exec_lock);
   if(ops) { ops->begin(ioRequest); return; }
   ioRequest->io_Error = IOERR_NOCMD;
   shim_io_done(ioRequest);
}

void SendIO(struct IORequest *ioRequest)
{
   ioRequest->io_Flags = 0;
   BeginIO(ioRequest);
}

BYTE DoIO(struct IORequest *ioRequest)
{
   ioRequest->io_Flags = IOF_QUICK;
   BeginIO(ioRequest);
   return(WaitIO(ioRequest));
}

struct IORequest *CheckIO(struct IORequest *ioRequest)
{
   UBYTE type;
   if(ioRequest->io_Flags & IOF_QUICK) return(ioRequest);
   pthread_mutex_lock(&exec_lock);
   type = ioRequest->io_Message.mn_Node.ln_Type;
   pthread_mutex_unlock(&exec_lock);
   return(type == NT_MESSAGE ? NULL : ioRequest);
}

/* Wait for a request to finish and take its reply off the port */
BYTE WaitIO(struct IORequest *ioRequest)
{
   struct MsgPort *port = ioRequest->io_Message.mn_ReplyPort;
   if(ioRequest->io_Flags & IOF_QUICK) return(ioRequest->io_Error);
   pthread_mutex_lock(&exec_lock);
   while(ioRequest->io_Message.mn_Node.ln_Type == NT_MESSAGE)
   {
      pthread_mutex_unlock(&exec_lock);
      if(port) Wait(1UL << port->mp_SigBit);
      else     usleep(1000);
      pthread_mutex_lock(&exec_lock);
   }
   if(ioRequest->io_Message.mn_Node.ln_Type == NT_REPLYMSG && port)
   {
      Remove(&ioRequest->io_Message.mn_Node);
      ioRequest->io_Message.mn_Node.ln_Type = NT_FREEMSG;
   }
   pthread_mutex_unlock(&exec_lock);
   return(ioRequest->io_Error);
}

LONG AbortIO(struct IORequest *ioRequest)
{
   const struct ShimDeviceOps *ops = ops_of(ioRequest);
   if(ops && ops->abort && !CheckIO(ioRequest)) ops->abort(ioRequest);
   return(0);
}

APTR CreateIORequest(struct MsgPort *port, ULONG size)
{
   struct IORequest *io;
   if(!port || size < sizeof(struct Message)) return(NULL);
   if(!(io = AllocMem(size, MEMF_PUBLIC|MEMF_CLEAR))) return(NULL);
   io->io_Message.mn_Node.ln_Type = NT_REPLYMSG;
   io->io_Message.mn_ReplyPort    = port;
   io->io_Message.mn_Length       = (UWORD)size;
   return(io);
}

void DeleteIORequest(APTR iorequest)
{
   struct IORequest *io = iorequest;
   if(io) FreeMem(io, io->io_Message.mn_Length);
}

struct IORequest *CreateExtIO(struct MsgPort *port, LONG ioSize)
{
   return(ioSize > 0 ? CreateIORequest(port, (ULONG)ioSize) : NULL);
}

void DeleteExtIO(struct IORequest *ioExt)
{
   DeleteIORequest(ioExt);
}

struct IOStdReq *CreateStdIO(struct MsgPort *port)
{
   return(CreateIORequest(port, sizeof(struct IOStdReq)));
}

void DeleteStdIO(struct IOStdReq *ioReq)
{
   DeleteIORequest(ioReq);
}

/* ================================================================ */

static void init_graphics(struct Library *lib)
{
   struct GfxBase *gfx = (struct GfxBase *)lib;
   const char *d = getenv("AMIGA_DISPLAY");      /* "PAL" (default)/"NTSC" */
   gfx->ActiView = calloc(1, sizeof(struct View));
   gfx->DisplayFlags = (d && !strcasecmp(d, "NTSC")) ? NTSC : PAL;
}

/* Known libraries: the base structure each one needs. */
static const struct KnownLibrary {
   const char  *name;
   size_t       size;
   void       (*init)(struct Library *);
} known[] = {
   { "exec.library",      sizeof(struct Library),       NULL          },
   { "dos.library",       sizeof(struct Library),       NULL          },
   { "graphics.library",  sizeof(struct GfxBase),       init_graphics },
   { "intuition.library", sizeof(struct IntuitionBase), NULL          },
   { "layers.library",    sizeof(struct Library),       NULL          },
   { "utility.library",   sizeof(struct Library),       NULL          },
   { "asl.library",       sizeof(struct Library),       NULL          },
#ifdef SHIM_HAVE_AREXX
   /* ARexx: macros on Regina REXX or Lua (shim_rexx.c, shim_regina.c,
      shim_lua.c) */
   { "rexxsyslib.library",sizeof(struct RxsLib),        NULL          },
#endif
   /* Without either, rexxsyslib.library (ARexx) is absent: OpenLibrary()
    * fails, as on an Amiga without ARexx, so a program greys out its
    * ARexx menus itself (AMPlot: InitRexx()). See shim_rexx.c. */
   /* shim_icon.c (tool types: no icons), shim_fonts.c (every font is the
    * built-in one), shim_iffparse.c (writing IFF files) */
   { "icon.library",      sizeof(struct Library),       NULL          },
   { "diskfont.library",  sizeof(struct Library),       NULL          },
   { "iffparse.library",  sizeof(struct Library),       NULL          },
};
#define NKNOWN (sizeof(known) / sizeof(known[0]))

/* Every base handed out so far (guarded by exec_lock). */
static struct ShimLibrary {
   char            *name;
   struct Library  *base;
} *opened = NULL;
static size_t nopened = 0;

/* Is AMIGA_LIBTRACE set to show successful opens and closes? */
static int lib_trace(void)
{
   static int state = -1;
   if(state < 0)
   {
      const char *env = getenv("AMIGA_LIBTRACE");
      state = env && *env && strcmp(env, "0") &&
              strcasecmp(env, "no") && strcasecmp(env, "off");
   }
   return(state);
}

/* Report on stderr: always if `failed`, otherwise only when tracing */
static void log_lib(int failed, const char *fmt, ...)
{
   va_list ap;
   if(!failed && !lib_trace()) return;
   va_start(ap, fmt);
   fputs("LIB: ", stderr);
   vfprintf(stderr, fmt, ap);
   fputc('\n', stderr);
   va_end(ap);
}

/* Create the base for `file`; NULL if the shim does not provide it
 * (*isknown = 0) or out of memory. Caller holds exec_lock. */
static struct Library *new_base(const char *file, ULONG version, int *isknown)
{
   const struct KnownLibrary *k = NULL;
   struct ShimLibrary *grown;
   struct Library *base;
   size_t i;
   char   id[96];

   for(i = 0; i < NKNOWN; i++)
      if(!strcmp(known[i].name, file)) { k = &known[i]; break; }
   *isknown = (k != NULL);
   if(!k) return(NULL);
   if(!(base = calloc(1, k->size))) return(NULL);
   if(!(grown = realloc(opened, (nopened + 1) * sizeof(*opened))))
   {
      free(base);
      return(NULL);
   }
   opened = grown;
   opened[nopened].name  = strdup(file);
   opened[nopened].base  = base;
   nopened++;

   base->lib_Node.ln_Type = NT_LIBRARY;
   base->lib_Node.ln_Name = opened[nopened-1].name;
   base->lib_Version      = version > SHIM_LIB_VERSION ? (UWORD)version
                                                       : SHIM_LIB_VERSION;
   base->lib_Revision     = SHIM_LIB_REVISION;
   base->lib_PosSize      = (UWORD)k->size;
   snprintf(id, sizeof(id), "%s %u.%u (Linux shim)", file,
            base->lib_Version, SHIM_LIB_REVISION);
   base->lib_IdString     = strdup(id);
   if(k->init) k->init(base);
   return(base);
}

struct Library *OpenLibrary(CONST_STRPTR libName, ULONG version)
{
   const char     *file;
   struct Library *base = NULL;
   size_t          i;
   int             isknown = 0;

   if(!libName)
   {
      log_lib(1, "OpenLibrary(NULL, %lu) -> NULL", (unsigned long)version);
      return(NULL);
   }
   /* "LIBS:foo.library" or "dir/foo.library" -> "foo.library" */
   file = strrchr(libName, '/');
   if(!file) file = strrchr(libName, ':');
   file = file ? file + 1 : libName;

   pthread_mutex_lock(&exec_lock);
   for(i = 0; i < nopened; i++)
      if(!strcmp(opened[i].name, file))
      {
         base = opened[i].base;
         isknown = 1;
         break;
      }
   if(!base) base = new_base(file, version, &isknown);
   if(base)
   {
      if(version > base->lib_Version)      /* asked again for more */
         base->lib_Version = (UWORD)version;
      base->lib_OpenCnt++;
   }
   pthread_mutex_unlock(&exec_lock);

   if(!base)
      log_lib(1, "OpenLibrary(\"%s\", %lu) -> NULL (%s)",
              libName, (unsigned long)version,
              isknown ? "out of memory" : "not provided by the shim");
   else
      log_lib(0, "OpenLibrary(\"%s\", %lu) -> %p v%u%s, open count %u",
              libName, (unsigned long)version, (void *)base,
              base->lib_Version,
              version > SHIM_LIB_VERSION ? " (version faked)" : "",
              base->lib_OpenCnt);
   return(base);
}

void CloseLibrary(struct Library *library)
{
   size_t i;
   const char *name = NULL;
   int    over = 0;
   UWORD  cnt = 0;

   if(!library) { log_lib(0, "CloseLibrary(NULL): ignored"); return; }
   pthread_mutex_lock(&exec_lock);
   for(i = 0; i < nopened; i++)
      if(opened[i].base == library) { name = opened[i].name; break; }
   if(name)
   {
      if(library->lib_OpenCnt == 0) over = 1;
      else library->lib_OpenCnt--;     /* bases stay resident, like ROM libs */
      cnt = library->lib_OpenCnt;
   }
   pthread_mutex_unlock(&exec_lock);

   if(!name)
      log_lib(1, "CloseLibrary(%p): not a library base", (void *)library);
   else if(over)
      log_lib(1, "CloseLibrary(\"%s\"): closed more often than opened", name);
   else
      log_lib(0, "CloseLibrary(\"%s\"), open count %u", name, cnt);
}
