/* Stand-in for <prosuite/prosuite.h> from R. J. Mical's ProSuite (Fish
 * disk 107), which is not in this repository. The colour requester
 * (routines/ColReq, ColWindow/) relies on it for the Intuition/graphics
 * headers and two macros; nothing else it used is referenced. */
#ifndef PROSUITE_PROSUITE_H
#define PROSUITE_PROSUITE_H
#include <exec/exec.h>
#include <intuition/intuition.h>
#include <graphics/gfx.h>

#define FOREVER  for(;;)
#define NOT      !
#endif
