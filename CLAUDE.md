Claude contribution
===================

Do not modify any of the source except in the 'linux' directory which
contains an SDL2 shim that you wrote for me already. Scan all other
source files and list: (1) every Amiga header included, (2) every
AmigaOS function, struct, and constant used, (3) any compiler-specific
extensions (__saveds, __asm, register __a0, #pragma), and (4) any
big-endian or BPTR assumptions.

If necessary, update the amiga_compat.h file in the shim

Ensure Amiga header paths in the shim/include/ (e.g.,
shim/include/proto/exec.h, shim/include/dos/dos.h) are resolved so
#include <proto/exec.h> in src/ resolves to your shim without changing
the #include lines in the original source code.

Create a build file (CMakeLists.txt or Makefile) that compiles the
original C source code with -Ishim/include and -include
shim/include/amiga_compat.h (forcing compiler-extension macros into
every file without touching the original source).

resolve the original source issues such that the modified code will still work on the Amiga

add the missing OS 2.0 constants and PI to the shim

I have now added the STSLib.h file and other files that it
includes. Note that these are named in camel case instead of lower
case.

Fix these such that the modified code will still work on the Amiga

Create A build file (CMakeLists.txt or Makefile) that compiles src/*.c with -Ishim/include and -include shim/include/amiga_compat.h (forcing compiler-extension macros into every file without touching the original source

