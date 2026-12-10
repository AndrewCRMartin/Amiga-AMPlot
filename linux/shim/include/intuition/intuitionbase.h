/* Shim <intuition/intuitionbase.h>.
 * MoG reads IntuitionBase->LibNode.lib_Version (>= 36 means OS 2.0, which
 * enables the public-screen path); the shim reports version 40. */
#ifndef INTUITION_INTUITIONBASE_H
#define INTUITION_INTUITIONBASE_H
#include <exec/libraries.h>
#include <graphics/view.h>
#include <intuition/intuition.h>

struct IntuitionBase {
   struct Library  LibNode;
   struct View     ViewLord;
   struct Window  *ActiveWindow;
   struct Screen  *ActiveScreen;
   struct Screen  *FirstScreen;
   ULONG           Flags;
   WORD            MouseY, MouseX;
   ULONG           Seconds;
   ULONG           Micros;
   /* remaining fields are private to Intuition: omitted */
};
#endif /* INTUITION_INTUITIONBASE_H */
