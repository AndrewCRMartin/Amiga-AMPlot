/* Shim <utility/tagitem.h>: tag lists, used by OpenScreenTags().
 *
 * 64-bit note: on the Amiga ti_Data is a ULONG that also carries pointers
 * (e.g. SA_PubName,"MoGScreen"). Here ti_Data is a uintptr_t so a pointer
 * fits.
 *
 * Varargs tag functions (OpenScreenTags(...)) cannot simply read every
 * data item as uintptr_t: the original code passes integers as int
 * (e.g. SA_Depth, 4), and reading an int argument as a 64-bit type is
 * undefined (on x86-64 the upper half of a stack slot can be garbage).
 * So each tag is read as ULONG, and its data as a pointer (uintptr_t)
 * only for tags whose data is a pointer (SA_PubName, SA_Pens, SA_Title,
 * SA_Font, ...); integer tags are read as ULONG. MoG passes only
 * SA_PubName and SA_Pens (pointers). */
#ifndef UTILITY_TAGITEM_H
#define UTILITY_TAGITEM_H
#include <exec/types.h>

typedef ULONG Tag;

struct TagItem {
   Tag       ti_Tag;
   uintptr_t ti_Data;
};

#define TAG_DONE    (0L)
#define TAG_END     (0L)
#define TAG_IGNORE  (1L)
#define TAG_MORE    (2L)
#define TAG_SKIP    (3L)
#define TAG_USER    ((ULONG)(1UL<<31))
#endif /* UTILITY_TAGITEM_H */
