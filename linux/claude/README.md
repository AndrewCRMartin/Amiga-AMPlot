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

====================== END OF AMIGA-STYLE PORT =====================

TODO:

'Project > Set Pens' - the pen thickness isn't working on screen

'Project > Screen Palette' - the colour range should be 0-255 for Linux rather than 0-16. Implement a proper palette selector rather than only being able to put in the numbers. Also in 'Project > Set Pens' - allow coloured lines using the same palette selector.

Modify the PostScript and DR2D plotting code to use the actual colours specified for pens.


