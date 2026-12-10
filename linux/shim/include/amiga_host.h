/* Linux only: what a program needs to draw at the desktop's own
 * resolution, rather than in Amiga-sized pixels enlarged. AMPlot uses
 * it inside #ifdef __linux__; nothing on the Amiga has it.
 *
 *   HostScale()      desktop pixels for one Amiga pixel at which the
 *                    display shows the Amiga's own windows (at least
 *                    1; 1 where windows are not enlarged, as with the
 *                    SDL backend, which draws everything the Amiga way)
 *   WA_HostPixels    OpenWindowTags() tag, data TRUE: the window's
 *                    size, position and drawing are in desktop pixels
 *                    and it is shown as it is, not enlarged. Line and
 *                    area patterns (SetDrPt, SetAfPt) are drawn
 *                    HostScale() times larger in it, so they look as
 *                    they would in an Amiga window, and a console in it
 *                    uses an installed fixed-width font at that scale.
 *                    The screen must be big enough for it (open the
 *                    screen HostScale() times larger). Ignored where
 *                    HostScale() is 1.
 *   TextUp(rp, s, n) Text(), but turned a quarter turn anticlockwise so
 *                    it reads up the window: the baseline runs up from
 *                    the pen position (cp_x, cp_y), the tops of the
 *                    letters to its left. The pen moves up by the
 *                    text's TextLength(). */
#ifndef AMIGA_HOST_H
#define AMIGA_HOST_H
#include <utility/tagitem.h>

#define WA_HostPixels  (TAG_USER + 0x53480001UL)

#include <graphics/rastport.h>

double HostScale(void);
LONG   TextUp(struct RastPort *rp, CONST_STRPTR string, ULONG count);

#endif
