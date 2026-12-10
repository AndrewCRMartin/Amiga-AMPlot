/* Forced into routines/GetAFile.c only (see linux/CMakeLists.txt).
 *
 * GetAFile.c defines its own AslRequestTags() for SAS/C, as
 *    return(AslRequest(request, (struct TagItem *)&tags));
 * which reads the arguments after `tags` as a TagItem array in memory.
 * That holds for the 68000's stack calling convention only; on x86-64
 * they are in registers. The shim's AslRequestTags() (shim_asl.c) walks
 * them with va_arg. Making GetAFile.c's definition weak lets the shim's
 * win at link time, with no change to the original. */
#pragma weak AslRequestTags
