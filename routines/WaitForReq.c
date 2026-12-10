/***************************************************************************

   Program:    
   File:       WaitForReq.c
   
   Version:    V1.1
   Date:       06.02.91
   Function:   Wait until a requester has been satisfied
   
   Copyright:  SciTech Software 1991
   Author:     Andrew C. R. Martin
   Address:    SciTech Software
               23, Stag Leys,
               Ashtead,
               Surrey,
               KT21 2TD.
   Phone:      +44 (0372) 275775
   EMail:      UUCP: cbmuk!cbmuka!scitec!amartin
               JANET: andrew@uk.ac.ox.biop
               
****************************************************************************

   This program is not in the public domain, but it may be freely copied
   and distributed for no charge providing this header is included.
   The code may be modified as required, but any modifications must be
   documented so that the person responsible can be identified. If someone
   else breaks this code, I don't want to be blamed for code that does not
   work! The code may not be sold commercially without prior permission from
   the author, although it may be given away free with commercial products,
   providing it is made clear that this program is free and that the source
   code is provided with the program.

****************************************************************************

   Description:
   ============
   This routine waits until a requester gadget with the REQCLEAR flag set
   has been clicked. It returns the address of the gadget clicked. All the
   requester's gadgets may then be examined to find out what the user has
   done.

****************************************************************************

   Usage:
   ======
   APTR WaitForReq(Wind)
   Input:   struct Window     *Wind    Window on which the requester appears.
   Return:  APTR                       Message address from requester

****************************************************************************

   Revision History:
   =================
   V1.1  28.05.92    ANSIed

***************************************************************************/
#include <exec/types.h>
#include <intuition/intuition.h>
#include <proto/all.h>

APTR WaitForReq(struct Window *Wind)
{
   int                  counter;
   struct IntuiMessage  *message;
   ULONG                Signals;
   ULONG                MIClass;
   APTR                 MIAddress;

#ifndef DEBUG
   for(counter = 0; counter < 50000; counter++);
#endif

#if (DEBUG > 0)
   printf("Waiting for Requester...\n");
#endif

   /* Wait till the user has satisfied the Requester */
   do
   {
      Signals = Wait(1<<Wind->UserPort->mp_SigBit);
      while(message=(struct IntuiMessage *)
            GetMsg(Wind->UserPort))
      {
         /* On responding to the string gadget, or selecting the Cancel
            gadget, 2 messages are sent. The first is GADGETUP (why not
            down????) and the second is REQCLEAR. We need the address
            associated with the GADGETUP to check whether or not the
            Cancel gadget was selected.
         */
         if((MIClass = message->Class) == GADGETUP)
            MIAddress = message->IAddress;
#ifdef DEBUG
         printf("Message from requester %x,%d\n",MIClass,MIClass);
#endif
         ReplyMsg((struct Message *)message);
      }
   } while (MIClass != REQCLEAR);

   return(MIAddress);
}

