Claude contribution
===================

Resume with:
   claude --resume 7a30a555-1967-488a-adfe-f7944eccf54c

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

run the compiler and read any linker/compiler errors

Add the OS prototypes to amiga_compat.h and make implicit function declarations an error for the original sources

For Rxil (ARexx) functions, where called from the graphical interface, make the shim display a requester say that they are not available

Commit then deal with the other link problems

Fix any remaining problems in DBuff.c and getfile.c as well as the dr2d.c problem then commit

Add amplot to the default build target

commit

build amplot

add a .gitignore for build

commit

Add a configuration option (through an environment variable) to specify an editor to use when you select 'Project > Edit' from the menu

add CLAUDE.md to the commit and perform the commit

After requesters/windows appear and are then closed, make the main AMPlot window have focus again.

commit

Grey out the 'Fit > Rexx Fit...' menu option and the Rexx menu when running on Linux. They should still work on the Amiga

commit

Implement the ability to change text size in shim_fonts.c

Fix the TITLE problem

commit

when I exit the program it does a core dump freeing an invalid pointer

When running under linux, allow the use of any installed fonts

commit

add a section to the LaTex manual titled 'Linux version'. Add information on configuration
  via envirinment variables and using Linux fonts with AMPlot.ftrans

commit

When I move the console 'window' upwards so it is behind the main AMPlot 'window', there is no way to move it back again. Fix the two 'windows' so they can't be moved. Note: I put 'windows' in quote marks to indicate that these are Amiga windows on the Amiga screen, not Linux windows.

commit

The fills in barcharts and pie charts are not working properly. The fill is always solid event though a patterned fill is selected from the 'Lines > Fills' menu.

commit

I have just generated  OldExamples/out5.ps and it is causing an error in ghostscript. Can you find the error?

commit

convert testpie.dat PFill angles to degrees

commit
push

By default, AMPlot should not show the libraries being opened and closed. To display this information, a configuration environment variable should be set. Of course any failed opening of libraries should always be reported.

commit

push

add docs/amplot.pdf and the .sty files to the commit and push

====================== END OF AMIGA-STYLE PORT =====================

Change the menus and the requesters/windows to look like native linux
  windows. If it is easier to remove the shim and rewrite the original
  code to use SDL2 directly, then you may do so.

 the 'Lines > Style' menu item is not working to change the line style

he text is poor and pixelated

commit

 The numbers on the x-axis need to be moved down by about 0.2 of the text height

redo all the scaling so it is navive Linux rather than relying on Amiga size pixels, etc.
  Changing the original code is fine, but ensure it is in #ifdef __linux__ blocks with the old
  Amiga code retained in #else clauses

If I do a scatter plot, then it looks fine (using the default Pen 1). If I then use 'Style >
  Line Setup...' to change the point marker from the default cross, it doesn't work. Although
  it changes, when you exit that dialogue the graph disappears and when you go back to 'Style >
  Line Setup...' it has been reset to the blank marker. This didn't happen with the
  Amiga-style version.

commit

make the title for the y-axis properly rotated text rather than reading down the screen

commit

add the ability to resize the window and make the messages/console window much smaller


make the messages window smaller in the x-axis as well - about 1/3rd of the current size and
  make it resizeable

commit

'Project > Set Pens' - the pen thickness isn't working on screen


'Project > Set Pens' shows default pens ranging from 0.25 to 2.0 in size. Currently, on
  screen, 0.25 and 0.5 look the same, so everything should be increased in size on screen such
  that 0.25 is 1 pixel

 Change the axis ticks to be half the thickness of the axis

commit

'Project > Screen Palette' - the colour range should be 0-255 for Linux rather than 0-16. Implement a proper palette selector rather than only being able to put in the numbers. Also in 'Project > Set Pens', allow coloured lines using the same palette selector. Make sure you use the full 16.7 million colour palette for the palette selector and for the Pens. The screen palette will still be restricted to picking just 4 of those.

Add the pen colours to the PostScript and DR2D output

Make the pointer look better with 'WAIT' and the cross

Replace the current method of specifying a font by giving the name in a text box with a proper font selector. The same selector should be used everywhere that a font can be specified in the interface. Again this needs to be in #ifdef __linux__ blocks.

Add a scroll bar to the messages window so older messages can be accessed. Currently when the window is small older messages do not appear when the window is resized.

The scrollbar doesn't resize when I resize the message window. In addition, it should only appear when there are more messages than can be seen in the window at its current size.

Change the default screen palette to swap colours 0 and 2 (i.e. 0 should be #FFFFFF and 2 should be #AAAAAA)

Under 'Project > Plot' Add support for SVG output - this should be available in the original Amiga version as well as the Linux ports

Under 'Project > Plot' Add support for PNG output - this should be available in the original Amiga version as well as the Linux ports

Under 'Project > Plot' Add support for PDF output - this should be available in the original Amiga version as well as the Linux ports

Update all the function definitions in the original code to use ANSI-style definitions rather than K&R.

Since the new line widths were implemented, redrawing of the 'Fit > Regression' line has become very slow; the other regression lines are still as fast as they were.

With 'Fit > Regression', there is an option to write the fitting information to a file. The messages window reports that this is called AMPlotFit.data, but I don't know where this file is written. Add a file requester to specify its name and location and make sure it only gets written when parameters for the fit, or the dataset have been changed (rather than every time the line is redrawn).

Can you find a Rexx library for linux that can allow a 'Rexx port' for a script to interact as it did with ARexx?

>>> sudo dnf -y install regina-rexx regina-rexx-devel regina-rexx-doc regina-rexx-libs

Regina is installed = go ahead with stage 1

commit and push and then go ahead with stage 2

commit and push

Add Lua support which mimics what the Rexx support does, but with Lua. This is for macros only (including fitting). No equivalent of rx is needed to access to access amplot from an external Lua script.

Rename the macro file requesters on Linux and make them filter by extension. Allow .rx, .rex, .rexx for Rexx and allow .lua for Lua

commit and push

Plots generated with a macro are not being generated in the output plots (PostScript, PDF, etc.). Modify the code so that any rendering done by a macro also appears in the output.

commit and push

Provide a way to remove the plot generated by a macro. For example, when a macro has been run, give a check mark on the menu next to it; when the menu item is selected again, the plot is removed and the check mark is removed. Selecting the menu item again then gives the file requester to run another macro.

### Resume with
###    claude --resume 7a30a555-1967-488a-adfe-f7944eccf54c
