Building and installing AMPlot
==============================

AMPlot can be built in three versions from the same sources:

| Version          | Runs on           | Built with                    | Looks like                                   |
|------------------|-------------------|-------------------------------|----------------------------------------------|
| Linux/GTK        | Linux             | CMake, GCC, GTK 3 and SDL2    | a Linux program: desktop windows, menus, file and font choosers |
| Linux/SDL        | Linux             | CMake, GCC and SDL2           | the Amiga: one window showing the Amiga screen, with Amiga requesters |
| Amiga            | AmigaOS 1.3 or later | SAS/C                      | the original                                 |

The two Linux versions compile the original Amiga sources (`current/`,
`STSLib/`, `routines/`) against an AmigaOS emulation layer, the *shim*,
in `linux/shim/`. They differ only in how the shim shows the display. A
build directory holds one or the other, so build each in its own
directory.

Contents:

1. [Linux/GTK](#1-linuxgtk)
2. [Linux/SDL](#2-linuxsdl)
3. [Amiga](#3-amiga)


1 Linux/GTK
-----------

### 1.1 What must be installed to build it

| Needed for                          | Fedora package        | Debian/Ubuntu package            | If it is missing                         |
|-------------------------------------|-----------------------|----------------------------------|------------------------------------------|
| Compiling                           | `gcc`, `cmake` (3.16 or later), `python3`, `pkgconf` | `gcc`, `cmake`, `python3`, `pkg-config` | no build                    |
| The shim (always)                   | `SDL2-devel`          | `libsdl2-dev`                    | no build                                 |
| The GTK display                     | `gtk3-devel`          | `libgtk-3-dev`                   | the SDL version is built instead (or the configure step stops, with `-DAMIGA_BACKEND=GTK`) |
| Fonts in the graph                  | `freetype-devel`, `fontconfig-devel` | `libfreetype-dev`, `libfontconfig-dev` | all screen text is in one built-in font |
| ARexx macros (and the `rx` command) | `regina-rexx-devel`   | `libregina3-dev`                 | no Rexx macros, and `rx` is not built    |
| Lua macros (Lua 5.3 or later)       | `lua-devel`           | `liblua5.4-dev`                  | no Lua macros                            |

With neither Regina nor Lua, the **Macros** menu and **Fit > Macro fit**
are greyed out, as on an Amiga without ARexx.

For the screen to show the standard PostScript fonts in matching
typefaces, also install the URW fonts (Fedora `urw-base35-fonts`,
Debian `fonts-urw-base35`). These are needed only when AMPlot runs.

Fedora, everything:

    sudo dnf install gcc cmake python3 pkgconf SDL2-devel gtk3-devel \
        freetype-devel fontconfig-devel regina-rexx-devel lua-devel \
        urw-base35-fonts

Debian or Ubuntu, everything:

    sudo apt install gcc cmake python3 pkg-config libsdl2-dev libgtk-3-dev \
        libfreetype-dev libfontconfig-dev libregina3-dev liblua5.4-dev \
        fonts-urw-base35

### 1.2 Building

From the top of the repository:

    cmake -S linux -B build -DAMIGA_BACKEND=GTK -DCMAKE_BUILD_TYPE=Release
    cmake --build build -j
    (cd build && ctest)

`-DAMIGA_BACKEND=GTK` makes the configure step stop if GTK 3 is not
found, so that you don't get the SDL version without noticing. Without
the option, GTK is used if it is installed, otherwise SDL.
`CMAKE_BUILD_TYPE` defaults to `RelWithDebInfo`.

The configure step lists what it found. A full build on Fedora 38:

    $ cmake -S linux -B build -DAMIGA_BACKEND=GTK -DCMAKE_BUILD_TYPE=Release
    ...
    -- Shim display: GTK 3 (native windows)
    -- Shim fonts: installed fonts (FreeType, fontconfig)
    -- Shim ARexx: Regina REXX (/usr/lib64/libregina.so)
    -- Shim ARexx: Lua macros (Lua 5.4.0)
    -- Configuring done
    -- Generating done
    $ cmake --build build -j
    ...
    [ 96%] Built target rx
    [100%] Built target amplot
    $ (cd build && ctest)
    ...
    100% tests passed, 0 tests failed out of 1

A line ending `not available` or `built-in font only` means the package
for that feature (Section 1.1) was not found. Install it, then run the
same `cmake -S linux -B build ...` line again.

The build makes two programs:

| File          | What it is                                                           |
|---------------|----------------------------------------------------------------------|
| `build/amplot`| AMPlot                                                               |
| `build/rx`    | runs an ARexx program from a shell, as `rx` does on the Amiga, and can send commands to a running AMPlot (built only with Regina) |

To try AMPlot without installing it:

    ./build/amplot distrib/Samples/demo1.dat

Other build options:

| Option              | Effect                                               |
|---------------------|------------------------------------------------------|
| `-DAMIGA_LUA=OFF`   | leaves out Lua macros, even if Lua is installed      |
| `-DREGINA_INCLUDE_DIR=dir -DREGINA_LIBRARY=file` | name Regina's `rexxsaa.h` directory and `libregina.so` file, if CMake does not find them |

### 1.3 Installing

There is no `make install`. The programs don't need anything from the
source or build directories once they are built, so installing them is
just copying them.

For yourself only, into `~/.local/bin` (on the `PATH` of most Linux
desktops):

    install -D -m 755 build/amplot ~/.local/bin/amplot
    install -D -m 755 build/rx     ~/.local/bin/rx

For everyone, into `/usr/local/bin`:

    sudo install -m 755 build/amplot /usr/local/bin/amplot
    sudo install -m 755 build/rx     /usr/local/bin/rx

Skip the `rx` line if `build/rx` was not built. If another program
called `rx` is already installed, give AMPlot's a different name, such
as `amplot-rx`.

AMPlot's own files go in the user's AmigaOS directory,
`~/.config/amiga`. In it, each Amiga device or assign is a directory
named after it: `S:` is `~/.config/amiga/S`, `REXX:` is
`~/.config/amiga/REXX`. Two environment variables move them: set
`AMIGA_ROOT` to use another directory, or `AMIGA_ASSIGN_S` (and so on)
for one assign.

| File                    | Where it goes                        | Needed?                              |
|-------------------------|--------------------------------------|--------------------------------------|
| Font translation table  | `~/.config/amiga/S/amplot.ftrans`, or the directory AMPlot is started in | optional: without it, the PostScript fonts are shown in the matching URW fonts |
| ARexx and Lua macros    | `~/.config/amiga/REXX/`, or give their full path | optional: needed only to run a macro by name without its path |
| Samples                 | anywhere, for example `~/amplot/Samples` | optional                         |

For example:

    mkdir -p ~/.config/amiga/S ~/.config/amiga/REXX ~/amplot
    cp -r distrib/Samples ~/amplot/
    cp distrib/Samples/*.rexx ~/.config/amiga/REXX/

`distrib/amplot.ftrans` is the table written for the Amiga. AMPlot reads
it on Linux too, but a table naming Linux fonts gives a better screen
display. The manual's section "Using Linux fonts" describes how to
write one, then save it as `~/.config/amiga/S/amplot.ftrans`.

The manual is `docs/amplot.tex`. To make a PDF of it:
`cd docs && pdflatex amplot.tex && pdflatex amplot.tex`.

### 1.4 Where the libraries must be installed

**When building.** CMake looks for each library in the system's standard
places (`/usr` and `/usr/local`):

- SDL2 by its CMake package file (`lib64/cmake/SDL2` or
  `lib/<arch>/cmake/SDL2`);
- GTK 3, FreeType, fontconfig and Lua through `pkg-config` and their `.pc`
  files (`lib64/pkgconfig` or `lib/<arch>/pkgconfig`);
- Regina by its header `rexxsaa.h` (in `include`) and its library
  `libregina.so` (in `lib64` or `lib`).

Distribution packages put them all where they are found. A library you
built yourself into another prefix, such as `/opt/regina` or
`$HOME/local`, must be named when configuring:

    PKG_CONFIG_PATH=$HOME/local/lib/pkgconfig \
    cmake -S linux -B build -DCMAKE_PREFIX_PATH=$HOME/local

`CMAKE_PREFIX_PATH` is where CMake looks for SDL2 and Regina, and
`PKG_CONFIG_PATH` is where `pkg-config` looks for the `.pc` files of
GTK, FreeType, fontconfig and Lua. Give several directories separated
by `;` for CMake and `:` for `pkg-config`.

**When running.** AMPlot is linked to the shared libraries, so the
dynamic linker must find them each time it starts:

| Library          | Shared object it needs       |
|------------------|------------------------------|
| SDL2             | `libSDL2-2.0.so.0`           |
| GTK 3            | `libgtk-3.so.0` (and the GTK libraries it uses) |
| FreeType         | `libfreetype.so.6`           |
| fontconfig       | `libfontconfig.so.1`         |
| Regina REXX      | `libregina.so.3`             |
| Lua              | `liblua-5.4.so` (Fedora) or `liblua5.4.so.0` (Debian) |

Packages install them in the linker's own directories (`/usr/lib64` on
Fedora, `/usr/lib/x86_64-linux-gnu` on Debian and Ubuntu, for x86-64).
A library installed elsewhere needs one of these:

- Under `/usr/local/lib` or `/usr/local/lib64`: run `sudo ldconfig` after
  installing the library. Check that the directory is listed in a file
  in `/etc/ld.so.conf.d/`; if it isn't, add a file listing it, then run
  `ldconfig` again.
- In a directory of your own: list it in `LD_LIBRARY_PATH` when running
  AMPlot, for example
  `LD_LIBRARY_PATH=$HOME/local/lib ~/.local/bin/amplot`.

To see which libraries AMPlot uses, and whether each is found:

    ldd build/amplot

Any line saying `not found` names a library the linker cannot find.

Regina and Lua are libraries linked into AMPlot, not separate programs.
Neither needs to be running. `rexx` and `lua` programs need not be
installed.

### 1.5 Running

    amplot                      # empty graph
    amplot mydata.dat           # with a datafile

The manual's "Running AMPlot on Linux" section lists the environment
variables, such as `AMPLOT_EDITOR` (the editor for **Project > Edit**),
`AMIGA_SCALE` and `AMIGA_PLT`.


2 Linux/SDL
-----------

The SDL version shows AMPlot as it looked on the Amiga: one window
holding the Amiga screen, with Amiga menus, requesters and file
requester.

### 2.1 What must be installed to build it

As for Linux/GTK (Section 1.1), without GTK 3: SDL2 and the compiler
are required, and the fonts, Regina and Lua are optional in the same
way.

Fedora:

    sudo dnf install gcc cmake python3 pkgconf SDL2-devel \
        freetype-devel fontconfig-devel regina-rexx-devel lua-devel \
        urw-base35-fonts

Debian or Ubuntu:

    sudo apt install gcc cmake python3 pkg-config libsdl2-dev \
        libfreetype-dev libfontconfig-dev libregina3-dev liblua5.4-dev \
        fonts-urw-base35

### 2.2 Building

Use `-DAMIGA_BACKEND=SDL`, which builds the SDL version even when GTK is
installed, and a build directory of its own:

    cmake -S linux -B build-sdl -DAMIGA_BACKEND=SDL -DCMAKE_BUILD_TYPE=Release
    cmake --build build-sdl -j
    (cd build-sdl && ctest)

Example:

    $ cmake -S linux -B build-sdl -DAMIGA_BACKEND=SDL -DCMAKE_BUILD_TYPE=Release
    ...
    -- Shim display: SDL2
    -- Shim fonts: installed fonts (FreeType, fontconfig)
    -- Shim ARexx: Regina REXX (/usr/lib64/libregina.so)
    -- Shim ARexx: Lua macros (Lua 5.4.0)
    -- Configuring done
    -- Generating done
    $ cmake --build build-sdl -j
    ...
    [ 97%] Built target rx
    [100%] Built target amplot

The programs are `build-sdl/amplot` and `build-sdl/rx`. Try it with:

    ./build-sdl/amplot distrib/Samples/demo1.dat

### 2.3 Installing

As in Section 1.3. If the GTK version is installed too, give this one
another name:

    install -D -m 755 build-sdl/amplot ~/.local/bin/amplot-sdl

Both versions use the same files in `~/.config/amiga` (Section 1.3).
`rx` is the same program in both builds, so install just one of them.

### 2.4 Where the libraries must be installed

As in Section 1.4, without GTK. `ldd build-sdl/amplot` lists what this
build needs.


3 Amiga
-------

> These instructions come from the original build files (`current/makefile`,
> `current/linkfile`, `routines/makefile`, `STSLib/makefile` and the
> installation scripts in `distrib/Installation`). Nothing has been built
> on an Amiga since `svg.c`, `png.c` and `pdf.c` and the other 2026
> changes were added, so the Amiga build has not been tested with them.

### 3.1 What is needed

- An Amiga, or an emulator. AMPlot runs on AmigaOS 1.3 or later; the
  build needs whatever your SAS/C needs.
- **SAS/C** (Lattice C). AMPlot's own makefile, `current/makefile`, uses
  the SAS/C 5 commands `lc` (compiler) and `blink` (linker), run by
  `lmk`. The library makefiles (`STSLib/makefile`, `routines/makefile`)
  use the SAS/C 6 commands `sc` and `oml`, run by `smake`. SAS/C 6 has
  `sc`, `slink`, `oml` and `smake`; with SAS/C 6 alone, either use its
  SAS/C 5 compatibility commands, if your installation has them, or run
  each `lc` line in `current/makefile` as `sc` with the same file name,
  and link with `slink with linkfile` instead of `blink with linkfile`.
- The Amiga includes and `LIB:amiga.lib`, `LIB:lc.lib`, `LIB:lcm.lib`
  and `LIB:c.o`, which come with SAS/C.
- `LIB:rexxglue.o`, the stubs for `rexxsyslib.library` supplied with
  ARexx (not in this repository).

The other libraries the linker needs are in this repository, some ready
built and some built in Section 3.3:

| Library `current/linkfile` names | Comes from                               |
|----------------------------------|------------------------------------------|
| `user:stslib/stslib.lib`         | `STSLib/STSLib.lib` (ready built), or built from `STSLib/*.c` |
| `M:pdlib.lib`                    | `routines/PDLib.lib` (ready built)       |
| `M:Rexx/rxil.lib`                | `routines/Rexx/rxil.lib` (ready built; its source is only partly in the repository) |
| `M:amlib.lib`                    | built from `routines/` (Section 3.3)     |
| `M:amihelp.lib`                  | built from `routines/` (Section 3.3)     |

### 3.2 Copying the sources and making the assigns

Copy the whole repository to the Amiga, keeping its directory structure,
for example to `Work:AMPlotSrc`. Then, in a Shell, make the assigns the
build files use:

    ASSIGN user:   Work:AMPlotSrc
    ASSIGN M:      Work:AMPlotSrc/routines
    ASSIGN mylib:  Work:AMPlotSrc/routines

| Assign   | Used for                                                             |
|----------|----------------------------------------------------------------------|
| `user:`  | `user:stslib/stslib.lib` in `current/linkfile`: STSLib's directory (AmigaDOS names ignore case) |
| `M:`     | the libraries in `routines/`: `M:amlib.lib`, `M:Rexx/rxil.lib`, ...  |
| `mylib:` | the headers in `routines/`: `"mylib:myio.h"`, `"mylib:rexx/rxil.h"`, ... |

Put these lines in `S:User-Startup` (`S:Startup-Sequence` on 1.3) to
keep them.

STSLib's headers must be in `INCLUDE:sts/`, because AMPlot includes
`<sts/stslib.h>`. `STSLib/install` copies them there, and copies
`STSLib.lib` into `LIB:`:

    CD user:STSLib
    EXECUTE install

### 3.3 Building the libraries

STSLib is ready built (`STSLib/STSLib.lib`). To rebuild it:

    CD user:STSLib
    SMAKE

Then build the libraries in `routines/`. `SMAKE` builds `maths.lib`,
`biop.lib`, `general.lib`, `plotting.lib` and `amigasupp.lib`. The two
libraries AMPlot's linkfile names are then made from their objects with
`oml`, adding the file requester and colour requester objects (already
built in `GetAFile/` and `ColReq/`):

    CD M:
    SMAKE all
    OML amlib.lib r indexf.o smooth.o svdfit.o robust.o generalmaths.o pad.o general.o array.o chresize.o csclip.o parse.o hpgl.o psroutines.o Make3D.o OnBoolGadget.o saferectfill.o messages.o Border3D.o clearwindow.o DBuff.o myio.o handlemenu.o font.o pointer.o disptype.o gadgmenu.o GetAFile.o STSAutoRequest.o text.o WaitForReq.o clipdraw.o movewords.o GetAFile/getfile.o GetAFile/safeclose.o ColReq/color.o ColReq/colordat.o ColReq/hsl.o
    OML amihelp.lib r disptype.o

The object list for `amlib.lib` is everything `routines/makefile`
compiles for maths, general, plotting and AmigaSupp. `blink` takes from
a library only the modules a program uses, so it does no harm that some
are in more than one library.

### 3.4 Building AMPlot

There are three builds, each in its own directory:

| Directory         | Build                                             | Program            |
|-------------------|---------------------------------------------------|--------------------|
| `current/`        | with debugging information (`-d3`)                | `current/AMPlot`   |
| `current/nodebug/`| without: the one that was distributed             | `current/nodebug/AMPlot` |
| `current/demo/`   | the demonstration version: no plot files are written (`DEMO_VERSION` in `demo/amplot.h`) | `current/demo/AMPlot` |

The `nodebug` and `demo` directories hold their own copies of the
headers. `current/makeall` copies them from `current/` before building,
so run its `COPY` lines (or `makeall` itself, which expects the sources
in `user:amplot/current`) after changing a header.

Example: the distributed build.

    CD user:current/nodebug
    LMK

`LMK` compiles each source in `current/` with a `current/nodebug/makefile`
line such as `lc -omain.o /main.c`, then links them with
`blink with linkfile`. The result is `current/nodebug/AMPlot`. The
build in `current/` is the same, with `CD user:current`, and gives
`current/AMPlot`.

### 3.5 Installing on the Amiga

The installation scripts in `distrib/Installation` install AMPlot from a
distribution floppy, labelled `AMPlot2:`, made by `makedistrib`.
Without a floppy, do the same by hand.

1. **The program.** Make a drawer and copy the program and its icon:

       MAKEDIR Work:AMPlot2
       COPY user:current/nodebug/AMPlot    Work:AMPlot2/AMPlot2
       COPY user:distrib/AMPlot2.info      Work:AMPlot2/AMPlot2.info

2. **The samples.**

       MAKEDIR Work:AMPlot2/Samples
       COPY user:distrib/Samples/#?        Work:AMPlot2/Samples
       COPY user:distrib/Samples.info      Work:AMPlot2/Samples.info

3. **The font translation table**, in `S:` (AMPlot looks first in the
   directory it is started from, then in `S:`). Use the version for
   your AmigaOS:

       COPY user:distrib/amplot.ftrans_V2.0  S:AMPlot.ftrans    ; 2.0 or later
       COPY user:distrib/amplot.ftrans_V1.3  S:AMPlot.ftrans    ; 1.3

4. **The fonts.** The Times and Helvetica screen fonts must be in
   `FONTS:`. They are on the AmigaOS Extras (1.3) or AmigaFonts2.0
   (2.0) disk:

       COPY AmigaFonts2.0:fonts/Times.font      FONTS:
       COPY AmigaFonts2.0:fonts/Times           FONTS:Times ALL
       COPY AmigaFonts2.0:fonts/Helvetica.font  FONTS:
       COPY AmigaFonts2.0:fonts/Helvetica       FONTS:Helvetica ALL

5. **The path**, to run AMPlot from a Shell: add
   `PATH Work:AMPlot2 ADD` to `S:User-Startup`.

**Libraries.** Except for those in ROM, the system libraries AMPlot uses
must be in `LIBS:`:

| Library               | In          | Needed for                                    |
|-----------------------|-------------|-----------------------------------------------|
| `intuition.library`, `graphics.library`, `dos.library`, `layers.library` | ROM | always (`layers.library` for PNG plots) |
| `diskfont.library`    | `LIBS:`     | the screen fonts. On 2.0, version 37 or later is needed for scalable (Compugraphic) fonts; see the manual's Installation section, and `Install-2.0-DFLib`, if `LIBS:` has only the "classic" version |
| `asl.library`         | `LIBS:` (2.0 and later) | the file requester; without it (1.3) AMPlot uses its own |
| `icon.library`        | `LIBS:`     | reading the icon's tooltypes                   |
| `iffparse.library`    | `LIBS:`     | IFF-DR2D plots                                 |
| `rexxsyslib.library`  | `LIBS:`     | ARexx macros; ARexx (`RexxMast`) must be running |

All of them come with AmigaOS 2.0. On 1.3, `iffparse.library` and ARexx
must be installed separately. Without them AMPlot still runs, but
without DR2D output or macros.

The manual's Installation section (`docs/amplot.tex`, Chapter 1)
describes the original installation scripts and the memory and display
AMPlot needs.
