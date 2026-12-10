/* Shim <exec/lists.h> */
#ifndef EXEC_LISTS_H
#define EXEC_LISTS_H
#include <exec/nodes.h>

struct List {
   struct Node *lh_Head;
   struct Node *lh_Tail;
   struct Node *lh_TailPred;
   UBYTE        lh_Type;
   UBYTE        l_pad;
};

/* The MinNode form, without type or pad (NDK). */
struct MinList {
   struct MinNode *mlh_Head;
   struct MinNode *mlh_Tail;
   struct MinNode *mlh_TailPred;
};

/* A List is its own head and tail node: lh_Head/lh_Tail and
 * lh_Tail/lh_TailPred overlay the ln_Succ/ln_Pred of two dummy nodes.
 * Code that walks lists this way type-puns, so the shim and the original
 * sources are compiled with -fno-strict-aliasing. */
#define IsListEmpty(x) \
   (((x)->lh_TailPred) == (struct Node *)(x))
#define NEWLIST(l) \
   ((l)->lh_TailPred = (struct Node *)(l), \
    (l)->lh_Tail     = NULL, \
    (l)->lh_Head     = (struct Node *)&(l)->lh_Tail)
#endif /* EXEC_LISTS_H */
