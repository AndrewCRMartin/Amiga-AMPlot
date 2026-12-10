/* Forced into routines/text.c only (see linux/CMakeLists.txt).
 *
 * ReqMessage(wind, string, flag) is defined both by STSLib (misc.c) and
 * by routines/text.c, which AMPlot also needs (ReqMessage2, ...). On the
 * Amiga, blink resolved it from the first library in current/linkfile,
 * user:stslib/stslib.lib. Making text.c's definition weak gives the same
 * result with GNU ld, with no change to the original. */
#pragma weak ReqMessage
