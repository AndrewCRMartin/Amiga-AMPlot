/* Shim <exec/nodes.h>: list node structures (NDK field order). */
#ifndef EXEC_NODES_H
#define EXEC_NODES_H
#include <exec/types.h>

struct Node {
   struct Node *ln_Succ;
   struct Node *ln_Pred;
   UBYTE        ln_Type;
   BYTE         ln_Pri;
   char        *ln_Name;
};

struct MinNode {
   struct MinNode *mln_Succ;
   struct MinNode *mln_Pred;
};

/* ln_Type values used by the message system */
#define NT_UNKNOWN    0
#define NT_TASK       1
#define NT_INTERRUPT  2
#define NT_DEVICE     3
#define NT_MEMORY     10
#define NT_MSGPORT    4
#define NT_MESSAGE    5
#define NT_FREEMSG    6
#define NT_REPLYMSG   7
#define NT_LIBRARY    9
#define NT_PROCESS    13
#define NT_FONT       11
#endif /* EXEC_NODES_H */
