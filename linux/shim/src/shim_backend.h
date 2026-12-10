/* Internal interface between the AmigaOS shim calls and the display
 * backend (amiga_gtk.c or amiga_sdl.c).
 * Nothing in the original MoG sources includes this. */
#ifndef SHIM_BACKEND_H
#define SHIM_BACKEND_H
#include "amiga_compat.h"

/* Bring the backend up and down. shim_backend_init() returns FALSE on failure. */
BOOL shim_backend_init(void);
void shim_backend_quit(void);

/* exec Wait() hook. While the calling thread's Task is inside Wait(),
 * `hook` is called repeatedly (with no exec lock held) instead of
 * sleeping. It should wait briefly for host events (e.g.
 * SDL_WaitEventTimeout) and turn them into IntuiMessages with PutMsg(),
 * which signals the waiting task. `wake`, if not NULL, is called (with
 * the exec lock held: it must not call exec) when another thread signals
 * that task, so a blocking hook can return early, e.g. by pushing an SDL
 * user event. Pass hook = NULL to remove. */
void shim_exec_set_wait_hook(void (*hook)(void), void (*wake)(void));

/* exec GetMsg() hook. When the task that set the wait hook calls GetMsg()
 * on an empty port, `hook` is called (no exec lock held) and the port is
 * tried once more, so programs that poll for input in a busy loop still
 * receive it. The hook should be cheap: throttle it. NULL removes it. */
void shim_exec_set_poll_hook(void (*hook)(void));
#endif
