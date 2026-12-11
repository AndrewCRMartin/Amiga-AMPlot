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
 *   HostDisplaySize(&w, &h)
 *                    the desktop's room for windows (its work area), in
 *                    its own pixels; 0 x 0 where windows are not opened
 *                    on the desktop (the SDL backend shows one screen
 *                    the Amiga way). A screen this size lets host-pixel
 *                    windows be made as large as the desktop.
 *   WA_SizeGadget    (and WFLG_SIZEGADGET) on a window on the desktop:
 *                    the user can resize it, within its MinWidth etc.
 *                    and the screen; the program gets IDCMP_NEWSIZE.
 *                    SizeWindow(), ChangeWindowBox() and WindowLimits()
 *                    work as on the Amiga.
 *   HostPaletteRequest(win, title, first, count, current)
 *                    a desktop dialog for the colours first to
 *                    first+count-1 of win's screen: the user picks one
 *                    (current to start with) and can make it any of
 *                    the 16.7 million colours, with a colour editor or
 *                    as red, green and blue of 0 to 255. The screen's
 *                    colours change as the user changes them; Cancel
 *                    puts them back. With count 1, just that colour is
 *                    edited. Returns the colour chosen, -1 for Cancel,
 *                    or -2 where there is no such dialog (SDL: use
 *                    something else).
 *   HostDialogs()    TRUE where the desktop's own dialogs
 *                    (HostPaletteRequest(), HostFontRequest()) are
 *                    there; FALSE with the SDL backend.
 *   HostFontRequest(win, title, name, namelen, &size, sample)
 *                    a desktop dialog to choose one of the 35 standard
 *                    PostScript fonts (Times-Roman, Helvetica-Bold,
 *                    ZapfChancery-MediumItalic, ...) by family and
 *                    style, and a size in points, showing sample (or
 *                    some letters) in it. name (namelen bytes) and size
 *                    are the font to start from and, if the user
 *                    clicks OK, the font chosen. The screen fonts
 *                    (OpenDiskFont()) know these names too. Returns 1
 *                    for OK, 0 for Cancel, -1 where there is no such
 *                    dialog (HostDialogs() is FALSE).
 *   SetHostPointer(win, kind)
 *                    the desktop's own pointer over win:
 *                    HOSTPOINTER_WAIT (busy) or HOSTPOINTER_CROSS
 *                    (crosshair, for picking a point), in the desktop's
 *                    cursor theme and size, in place of a SetPointer()
 *                    sprite. ClearPointer() or SetPointer() ends it.
 *   SetLineWidth(rp, w)
 *                    Draw() draws its lines w pixels wide (1: as on the
 *                    Amiga), in the line pattern, with round ends. It
 *                    sets the RastPort's PenWidth and PenHeight, which
 *                    the Amiga keeps but does not use. Lines in
 *                    COMPLEMENT mode stay one pixel wide.
 *   TextUp(rp, s, n) Text(), but turned a quarter turn anticlockwise so
 *                    it reads up the window: the baseline runs up from
 *                    the pen position (cp_x, cp_y), the tops of the
 *                    letters to its left. The pen moves up by the
 *                    text's TextLength().
 *   HostRexxLaunched()
 *                    the macro (command or function) that RxilLaunch()
 *                    last started, or NULL: each command that macro
 *                    sends to a port of this program carries the same
 *                    value in its RexxMsg's rm_TaskBlock (which in ARexx
 *                    points to the running macro's private data), so a
 *                    host can tell its commands from those of other
 *                    macros running at the same time. Commands from
 *                    other programs (rx) carry NULL.
 *   HostRexxRunning(macro)
 *                    TRUE while macro (from HostRexxLaunched()) has not
 *                    returned: its return has not been seen by
 *                    RxilCheckPort(), or not yet handled. A host waiting
 *                    for a macro's commands can stop when it is FALSE. */
#ifndef AMIGA_HOST_H
#define AMIGA_HOST_H
#include <utility/tagitem.h>

#define WA_HostPixels  (TAG_USER + 0x53480001UL)

#include <graphics/rastport.h>

double HostScale(void);
void   HostDisplaySize(LONG *width, LONG *height);
LONG   TextUp(struct RastPort *rp, CONST_STRPTR string, ULONG count);
void   SetLineWidth(struct RastPort *rp, LONG width);
#define HOSTPOINTER_WAIT   1
#define HOSTPOINTER_CROSS  2
void   SetHostPointer(struct Window *window, LONG kind);
BOOL   HostDialogs(void);
LONG   HostFontRequest(struct Window *window, CONST_STRPTR title,
                       STRPTR name, LONG namelen, double *size,
                       CONST_STRPTR sample);
LONG   HostPaletteRequest(struct Window *window, CONST_STRPTR title,
                          LONG first, LONG count, LONG current);
APTR   HostRexxLaunched(void);
BOOL   HostRexxRunning(APTR macro);

#endif
