/* cf: the font compiler of PLT: (PLT/cf.c, Rich Champeaux and Jimmy
 * Miller), compiled unchanged by including it here.
 *
 *    cf <font>      reads <font>.fnt, writes PLTDATA:<font>
 *
 * The font files are for PLT:'s handler (PLT/plt-handler, a 68000
 * binary), so they are written exactly as on the Amiga; this build
 * gives byte-identical copies of PLT/ascii and PLT/math-greek from
 * their .fnt sources (ctest plt_cf). cf.c needs four things changed
 * from outside:
 *
 * write   The file is raw shorts and longs: on the 68000, big-endian,
 *         with 32-bit longs. Here they are little-endian and longs are
 *         64 bits, so write() is cf_write(): each element, by the type
 *         of the buffer (short or long), is written as 2 or 4 big-endian
 *         bytes (SDL_SwapBE16/SDL_SwapBE32).
 * sscanf  "%d %d" is read into two shorts. That gives the right values
 *         on a 68000 only with a 16-bit int (the Amiga cf had one: the
 *         PLT/ascii header is 00 7f 00 0d 00 15, i.e. 127, 13, 21); with
 *         a 32-bit int each %d writes 4 bytes into a 2-byte short. So
 *         %d is read as %hd (cf_sscanf; cf.c's only sscanf).
 * open    "pltdata:<font>" is an AmigaDOS name: cf_open() translates it
 *         through the shim (AMIGA_ASSIGN_PLTDATA, else
 *         $AMIGA_ROOT/PLTDATA), and gives the new file a mode (cf.c
 *         passes none) and O_TRUNC, so an old, longer font leaves no
 *         tail.
 * exit    cf.c calls exit() with no status, only on errors: exit(1).
 *         Its main() has no return; the main() here returns 0. */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <limits.h>
#include <SDL_endian.h>
#include "shim_dos_internal.h"

static int     cf_open(const char *name, int flags);
static ssize_t cf_write(int fd, const void *buf, size_t n, int outsize,
                        size_t insize);
static int     cf_sscanf(const char *str, const char *format, ...);

#define open(name, flags) cf_open((name), (flags))
#define write(fd, buf, n) \
   cf_write((fd), (buf), (size_t)(n), \
            _Generic((buf), unsigned long *: 4, long *: 4, default: 2), \
            sizeof(*(buf)))
#define sscanf cf_sscanf
#define exit(...) (exit)(EXIT_FAILURE)
#define main cf_main
#include "../../PLT/cf.c"
#undef main
#undef exit
#undef sscanf
#undef write
#undef open

int main(int argc, char **argv)
{
   cf_main(argc, argv);
   return(0);
}

static int cf_open(const char *name, int flags)
{
   char host[PATH_MAX];
   if(shim_dos_hostpath(name, host, sizeof(host), 1) != SHIM_PATH_FILE)
      return(-1);
   return(open(host, flags | O_TRUNC, 0666));
}

/* n bytes of insize-byte host integers, as outsize-byte big-endian */
static ssize_t cf_write(int fd, const void *buf, size_t n, int outsize,
                        size_t insize)
{
   const unsigned char *p = buf;
   size_t i;
   for(i = 0; i + insize <= n; i += insize)
   {
      long long v;
      Uint16    s16;
      Uint32    s32;
      if(insize == 2)      { short s; memcpy(&s, p + i, 2); v = s; }
      else if(insize == 4) { int   s; memcpy(&s, p + i, 4); v = s; }
      else                 { long  s; memcpy(&s, p + i, sizeof(s)); v = s; }
      s16 = SDL_SwapBE16((Uint16)v);
      s32 = SDL_SwapBE32((Uint32)v);
      if(write(fd, outsize == 2 ? (const void *)&s16 : (const void *)&s32,
               (size_t)outsize) != outsize) return(-1);
   }
   return((ssize_t)n);
}

/* cf.c's only sscanf reads "%d %d" into shorts: read %d as %hd */
static int cf_sscanf(const char *str, const char *format, ...)
{
   char    fmt[64];
   size_t  i, o = 0;
   va_list ap;
   int     r;
   for(i = 0; format[i] && o < sizeof(fmt) - 2; i++)
   {
      fmt[o++] = format[i];
      if(format[i] == '%' && format[i + 1] == 'd') fmt[o++] = 'h';
   }
   fmt[o] = '\0';
   va_start(ap, format);
   r = vsscanf(str, fmt, ap);
   va_end(ap);
   return(r);
}
