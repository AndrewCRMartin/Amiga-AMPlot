/* Shim <exec/memory.h>: allocation attributes. On Linux there is no chip
 * RAM; MEMF_CHIP is accepted and ignored by the shim allocators. */
#ifndef EXEC_MEMORY_H
#define EXEC_MEMORY_H
#include <exec/types.h>

#define MEMF_ANY      0L
#define MEMF_PUBLIC   (1L<<0)
#define MEMF_CHIP     (1L<<1)
#define MEMF_FAST     (1L<<2)
#define MEMF_CLEAR    (1L<<16)
#define MEMF_LARGEST  (1L<<17)
#define MEMF_REVERSE  (1L<<18)
#define MEMF_TOTAL    (1L<<19)
#endif /* EXEC_MEMORY_H */
