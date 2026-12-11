# AMPlot on Linux: builds the original Amiga C sources against the SDL2
# AmigaOS shim, without changing a line of them.
#
#   cmake -S linux -B build && cmake --build build && ctest --test-dir build
#
# Every original source file is compiled with
#
#   -I linux/shim/include     <exec/types.h>, <proto/exec.h>, <sts/stslib.h>,
#                             ... resolve to the shim
#   -I linux/shim/mylib       "mylib:...", "m:...", "MyLib:..." and case
#                             aliases ("Plots_protos.h"): wrappers that
#                             include the original headers
#   -include linux/shim/include/amiga_compat.h
#                             forced in first: Amiga types with Amiga
#                             widths, and SAS/C's compiler extensions
#                             (__chip, far, register __a0, ...) emptied
#
# (target amiga_original). The libraries mirror what current/linkfile
# links on the Amiga:
#
#   stslib        STSLib/*.c                user:stslib/stslib.lib
#   amlib         routines/ (and the        M:amihelp.lib, M:pdlib.lib,
#                 GetAFile, ColReq parts)   M:amlib.lib
#   rxil          routines/Rexx/            M:Rexx/rxil.lib
#   amiga_shim    linux/shim/src/*.c        LIB:amiga.lib, lc.lib, lcm.lib:
#                                           the OS and SAS/C, over SDL2
#
# They are static libraries, so, as with blink, a module is linked only
# if something needs it.
#
# The program: current/*.c (the 21 objects of current/linkfile), linked
# with those libraries into the amplot executable (build/amplot):
#
#   cmake -S linux -B build && cmake --build build

cmake_minimum_required(VERSION 3.16)
project(AMPlotLinux C)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)   # used by tools/check64.py
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
   set(CMAKE_BUILD_TYPE RelWithDebInfo)
endif()

get_filename_component(TOP ${CMAKE_CURRENT_SOURCE_DIR}/.. ABSOLUTE)
set(SHIM_DIR ${CMAKE_CURRENT_SOURCE_DIR}/shim)

find_package(SDL2 REQUIRED CONFIG COMPONENTS SDL2 SDL2test)
find_package(Threads REQUIRED)
find_package(Python3 COMPONENTS Interpreter REQUIRED)

# The original sources include AmigaDOS names such as "mylib:general.h",
# which the shim provides as files with a colon in their names. In a
# dependency file make reads that colon as rule syntax, and every build
# after the first fails ("multiple target patterns"). This launcher
# drops those wrapper files from each .d file; the original headers they
# include stay listed (tools/depfile_nocolon.py).
set(ORIGINAL_LAUNCHER
   ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/depfile_nocolon.py)

# ---------------------------------------------------------------------
# How every original source file is compiled
# ---------------------------------------------------------------------
add_library(amiga_original INTERFACE)
target_include_directories(amiga_original INTERFACE
   ${SHIM_DIR}/include
   ${SHIM_DIR}/mylib)
target_compile_options(amiga_original INTERFACE
   "SHELL:-include ${SHIM_DIR}/include/amiga_compat.h"
   # Exec lists are walked through type-punned head/tail nodes
   # (shim/include/exec/lists.h).
   -fno-strict-aliasing
   # C89, the dialect SAS/C 6 compiled: a function defined without a
   # return type is int there, so GCC stops warning about the hundreds
   # of them. (It still warns, untagged, "data definition has no type",
   # about the K&R prototypes in headers that have no type at all, such
   # as routines/AmigaSupp.h; those cannot be switched off alone.) GNU
   # extensions keep // comments (routines/Rexx/rxil_fix/).
   -std=gnu89
   # C89 also allows calls to undeclared functions, silently. On a
   # 64-bit host such a call truncates a returned pointer to int, so it
   # is an error here. amiga_compat.h declares the OS functions in every
   # file; the original sources declare their own. The other warnings
   # that matter here (pointer/integer casts) are on by default.
   -Werror=implicit-function-declaration)

# ---------------------------------------------------------------------
# The shim: AmigaOS (exec, dos, intuition, graphics, asl, timer) and the
# SAS/C library extras, on SDL2
# ---------------------------------------------------------------------
file(GLOB SHIM_SOURCES CONFIGURE_DEPENDS ${SHIM_DIR}/src/*.c)
list(REMOVE_ITEM SHIM_SOURCES ${SHIM_DIR}/src/shim_regina.c   # see below
                              ${SHIM_DIR}/src/shim_lua.c)
# The display: GTK 3 (native windows, menus and widgets: amiga_gtk.c) if
# it is installed, else SDL2 (one window showing the Amiga screen:
# amiga_sdl.c). -DAMIGA_BACKEND=SDL chooses SDL2.
find_package(PkgConfig)
set(AMIGA_BACKEND "" CACHE STRING "Display backend: GTK or SDL")
if(PkgConfig_FOUND AND NOT AMIGA_BACKEND STREQUAL "SDL")
   pkg_check_modules(SHIM_GTK IMPORTED_TARGET gtk+-3.0)
endif()
if(SHIM_GTK_FOUND)
   list(REMOVE_ITEM SHIM_SOURCES ${SHIM_DIR}/src/amiga_sdl.c)
   message(STATUS "Shim display: GTK 3 (native windows)")
elseif(AMIGA_BACKEND STREQUAL "GTK")
   message(FATAL_ERROR "AMIGA_BACKEND=GTK but GTK 3 was not found")
else()
   list(REMOVE_ITEM SHIM_SOURCES ${SHIM_DIR}/src/amiga_gtk.c)
   message(STATUS "Shim display: SDL2")
endif()
add_library(amiga_shim STATIC ${SHIM_SOURCES})
if(SHIM_GTK_FOUND)
   target_link_libraries(amiga_shim PUBLIC PkgConfig::SHIM_GTK)
endif()
target_compile_definitions(amiga_shim PRIVATE _GNU_SOURCE)
target_include_directories(amiga_shim PUBLIC ${SHIM_DIR}/include)
target_compile_options(amiga_shim PRIVATE
   "SHELL:-include ${SHIM_DIR}/include/amiga_compat.h"
   -fno-strict-aliasing)
target_link_libraries(amiga_shim PUBLIC
   SDL2::SDL2 SDL2::SDL2test Threads::Threads m)
# Installed fonts (shim_fonts.c): found with fontconfig, drawn with
# FreeType. Optional: without them every font is the built-in one.
if(PkgConfig_FOUND)
   pkg_check_modules(SHIM_FONTS IMPORTED_TARGET freetype2 fontconfig)
endif()
if(SHIM_FONTS_FOUND)
   target_compile_definitions(amiga_shim PRIVATE SHIM_HAVE_SYSTEM_FONTS)
   target_link_libraries(amiga_shim PUBLIC PkgConfig::SHIM_FONTS)
   message(STATUS "Shim fonts: installed fonts (FreeType, fontconfig)")
else()
   message(STATUS "Shim fonts: built-in font only "
                  "(FreeType and fontconfig not found)")
endif()
# ARexx (shim_rexx.c, shim_regina.c, shim_lua.c): macros run on Regina
# REXX, if its library and header are installed (Fedora:
# regina-rexx-devel; Debian: libregina3-dev), and macros in Lua on Lua
# 5.3 or later, if it is installed (Fedora: lua-devel; Debian:
# liblua5.4-dev; -DAMIGA_LUA=OFF leaves it out). Both are optional:
# without either, ARexx is "not available", as on an Amiga without
# ARexx, and the Macros menu is greyed out.
# shim_regina.c, the one file that includes Regina's <rexxsaa.h>, is
# compiled on its own, without amiga_compat.h: Regina's LONG, ULONG,
# SHORT... are not the Amiga's.
find_path(REGINA_INCLUDE_DIR rexxsaa.h)
find_library(REGINA_LIBRARY NAMES regina)
add_library(shim_regina OBJECT ${SHIM_DIR}/src/shim_regina.c)
target_sources(amiga_shim PRIVATE $<TARGET_OBJECTS:shim_regina>)
if(REGINA_INCLUDE_DIR AND REGINA_LIBRARY)
   target_compile_definitions(amiga_shim  PRIVATE SHIM_HAVE_REGINA)
   target_compile_definitions(shim_regina PRIVATE SHIM_HAVE_REGINA)
   target_include_directories(shim_regina PRIVATE ${REGINA_INCLUDE_DIR})
   target_link_libraries(amiga_shim PUBLIC ${REGINA_LIBRARY})
   message(STATUS "Shim ARexx: Regina REXX (${REGINA_LIBRARY})")

   # rx: runs an ARexx program from a shell; it can address the ports of
   # running programs (linux/rx/rx.c, shim/src/shim_rexxsock.h)
   add_executable(rx ${CMAKE_CURRENT_SOURCE_DIR}/rx/rx.c
                     ${SHIM_DIR}/src/shim_regina.c
                     ${SHIM_DIR}/src/shim_rexxsock.c)
   target_compile_definitions(rx PRIVATE SHIM_HAVE_REGINA _GNU_SOURCE)
   target_include_directories(rx PRIVATE ${SHIM_DIR}/src
                                         ${REGINA_INCLUDE_DIR})
   target_link_libraries(rx PRIVATE ${REGINA_LIBRARY})
else()
   message(STATUS "Shim ARexx: Rexx macros not available "
                  "(Regina REXX not found)")
endif()

# Lua macros: shim_lua.c, the one file that includes Lua's headers, is
# compiled on its own too.
option(AMIGA_LUA "Run Lua macros, if Lua is installed" ON)
add_library(shim_lua OBJECT ${SHIM_DIR}/src/shim_lua.c)
target_sources(amiga_shim PRIVATE $<TARGET_OBJECTS:shim_lua>)
if(AMIGA_LUA AND PkgConfig_FOUND)
   pkg_search_module(SHIM_LUA IMPORTED_TARGET
                     lua5.4 lua-5.4 lua54 lua5.3 lua-5.3 lua53 lua>=5.3)
endif()
if(SHIM_LUA_FOUND)
   target_compile_definitions(amiga_shim PRIVATE SHIM_HAVE_LUA)
   target_compile_definitions(shim_lua   PRIVATE SHIM_HAVE_LUA)
   target_link_libraries(shim_lua   PRIVATE PkgConfig::SHIM_LUA)
   target_link_libraries(amiga_shim PUBLIC  PkgConfig::SHIM_LUA)
   message(STATUS "Shim ARexx: Lua macros (Lua ${SHIM_LUA_VERSION})")
else()
   message(STATUS "Shim ARexx: Lua macros not available "
                  "(Lua 5.3 or later not found)")
endif()
if((REGINA_INCLUDE_DIR AND REGINA_LIBRARY) OR SHIM_LUA_FOUND)
   target_compile_definitions(amiga_shim PRIVATE SHIM_HAVE_AREXX)
endif()
# Every system() call in the original code goes to the shim's, which
# translates AmigaDOS names (shim_system.c).
target_link_options(amiga_shim INTERFACE -Wl,--wrap=system)

# ---------------------------------------------------------------------
# STSLib (user:stslib/stslib.lib)
# ---------------------------------------------------------------------
file(GLOB STSLIB_SOURCES CONFIGURE_DEPENDS ${TOP}/STSLib/*.c)
add_library(stslib STATIC ${STSLIB_SOURCES})
target_link_libraries(stslib PRIVATE amiga_original)

# ---------------------------------------------------------------------
# SciTech's general library routines (M:amihelp.lib, M:pdlib.lib,
# M:amlib.lib): all of routines/, plus the old file requester that
# GetAFile() falls back to without asl.library (get_fname) and the
# colour requester (DoColorWindow). Test programs in these files are
# behind #ifdef and are not compiled.
# ---------------------------------------------------------------------
file(GLOB AMLIB_SOURCES CONFIGURE_DEPENDS ${TOP}/routines/*.c)
list(APPEND AMLIB_SOURCES
   ${TOP}/routines/GetAFile/getfile.c
   ${TOP}/routines/GetAFile/safeclose.c
   ${TOP}/routines/ColReq/color.c
   ${TOP}/routines/ColReq/colordat.c
   ${TOP}/routines/ColReq/hsl.c)
add_library(amlib STATIC ${AMLIB_SOURCES})
target_link_libraries(amlib PRIVATE amiga_original)

# Two functions are defined twice among the libraries. The original
# files are left alone; instead their definitions are made weak, from a
# forced-in header, so the right one wins (see each header):
#   AslRequestTags: routines/GetAFile.c's reads varargs as a 68000 stack
#                   frame; the shim's is used.
#   ReqMessage:     STSLib's, as blink chose on the Amiga (stslib.lib is
#                   first in current/linkfile); routines/text.c's is weak.
set_source_files_properties(${TOP}/routines/GetAFile.c PROPERTIES
   COMPILE_OPTIONS "-include;${SHIM_DIR}/weak/weak_AslRequestTags.h")
set_source_files_properties(${TOP}/routines/text.c PROPERTIES
   COMPILE_OPTIONS "-include;${SHIM_DIR}/weak/weak_ReqMessage.h")

# ---------------------------------------------------------------------
# Rxil, the ARexx interface library (M:Rexx/rxil.lib). Only part of its
# source is in the repository (the S1 revision's shell and fixes); the
# rest of rxil.lib exists only as a 68000 binary.
# ---------------------------------------------------------------------
add_library(rxil STATIC
   ${TOP}/routines/Rexx/rxil_shell.c
   ${TOP}/routines/Rexx/rxil_fix/check_port.c
   ${TOP}/routines/Rexx/rxil_fix/handle_return.c
   ${TOP}/routines/Rexx/rxil_fix/init.c)
target_link_libraries(rxil PRIVATE amiga_original)

# ---------------------------------------------------------------------
# AMPlot (current/linkfile)
# ---------------------------------------------------------------------
set(AMPLOT_SOURCES
   main.c menus.c requesters.c handlers.c FileIO.c plots.c commands.c
   axes.c fonts.c plotting.c svdfit.c smooth.c robust.c rexx.c
   psroutines.c barchart.c Piechart.c hpgl.c messages.c dr2d.c iffutil.c
   svg.c png.c pdf.c)
list(TRANSFORM AMPLOT_SOURCES PREPEND ${TOP}/current/)

add_library(amplot_objects OBJECT ${AMPLOT_SOURCES})
target_link_libraries(amplot_objects PRIVATE amiga_original)

add_executable(amplot $<TARGET_OBJECTS:amplot_objects>)
# Library order as in current/linkfile.
target_link_libraries(amplot PRIVATE stslib amlib rxil amiga_shim)

set_target_properties(stslib amlib rxil amplot_objects PROPERTIES
   C_COMPILER_LAUNCHER "${ORIGINAL_LAUNCHER}")

# ---------------------------------------------------------------------
# Tests
# ---------------------------------------------------------------------
enable_testing()
# Every #include in every original source resolves (tools/check_includes.py).
add_test(NAME include_paths
         COMMAND Python3::Interpreter
                 ${CMAKE_CURRENT_SOURCE_DIR}/tools/check_includes.py
                 ${CMAKE_C_COMPILER})
