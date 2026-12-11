/****************************************************************************

   Program:    STSLib
   File:       Menus.c
   
   Version:    V1.2
   Date:       19.11.91
   Function:   Routines to build menus
   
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
               
*****************************************************************************

   This program is copyright. Any copying without the permission of
   SciTech Software is illegal.

   Executables resulting from compiling with this code are freely
   distributable providing SciTech Software is acknowledged. Please see
   the manual for full distribution and copyright details.

*****************************************************************************

   Description:
   ============
   
   STSLib is a library of routines to build 3D-look gadgets, window-based
   requesters and menus which correct their size to match the current 
   screen font. Compatible with both AmigaDOS V1.3 and V2.0
   
>>>   NOTE:                                                              <<<
>>>   Assumes IntuitionBase has been opened and defined as an extern!    <<<

*****************************************************************************

   Usage:
   ======

*****************************************************************************

   Revision History:
   =================
   V1.2     14.05.92
   Modified release to include revisions V1.01-V1.08
   11.12.26 Function definitions in ANSI style: return types given (int
            where there was none), parameters declared in the list

****************************************************************************/
#include "sts_include.h"
  
/***************************************************************************/
/*>struct Menu *BuildMenu(struct Screen *scrn, struct Menu *prevmenu,
                          char *text)
   ------------------------------------------------------------------
   Input:   struct Screen  *scrn          Pointer to screen or NULL for
                                          Workbench (used to get font data)
            struct Menu    *prevmenu      Pointer to previous menu (or NULL
                                          if this is the first)
            char           *text          Text for menu title
   Returns: struct Menu *                 Pointer to built Menu structure
   
   Builds a menu structure. Positioning and formatting is automatic and will
   account for the default font of the screen supplied or WorkBench
*/
struct Menu *BuildMenu(struct Screen *scrn,
                       struct Menu   *prevmenu,
                       char          *text)
{
   struct Screen  WBscrn;
   struct Menu    *menu;
   int            width,
                  chwidth,
                  height;
   
   /* Allocate space for menu structure */
   menu = (struct Menu *)malloc(sizeof(struct Menu));
   if(menu==NULL) Die("BuildMenu(): Unable to allocate Menu memory.");
   
   /* Set width & height based on text size */
   if(scrn!=NULL)
   {
      chwidth = scrn->RastPort.TxWidth;
      width   = TextLength(&(scrn->RastPort), text, strlen(text))+chwidth;
      height  = scrn->RastPort.TxHeight;
   }
   else
   {
      /* Get Workbench data */
      GetScreenData(&WBscrn, sizeof(struct Screen), WBENCHSCREEN, NULL);
      chwidth = WBscrn.RastPort.TxWidth;
      width   = TextLength(&(WBscrn.RastPort), text, strlen(text))+chwidth;
      height  = WBscrn.RastPort.TxHeight;
   }
   
   /* Set up this menu structure */
   menu->NextMenu  = NULL;
   menu->LeftEdge  = menu->TopEdge  = 0;
   menu->Width     = width;
   menu->Height    = height;
   menu->Flags     = MENUENABLED;
   menu->MenuName  = text;
   menu->FirstItem = NULL;
   
   /* If there is a previous menu, link in this one and modify 
      its position
   */
   if(prevmenu!=NULL)
   {
      prevmenu->NextMenu = menu;
      menu->LeftEdge     = prevmenu->LeftEdge + prevmenu->Width + chwidth;
   }
   return(menu);
}

/***************************************************************************/
/*>struct MenuItem *BuildMenuItem(struct Screen *scrn, int type, 
                                  APTR *parent, char *text, char altkey,
                                  int fpen, int bpen, int check, int font)
   -----------------------------------------------------------------------
   Input:   struct Screen *scrn           Screen from which to obtain font
            int           type            0: item, 1: subitem
            APTR          *parent         Pointer to parent Menu (type = 0)
                                          or MenuItem (type = 1)
            char          *text           Text for menu item
            char          altkey          Command key (This is a char not
                                          a string!)
            int           fpen            Front pen   
            int           bpen            Back pen
            int           check           Control use of tick mark
                                             0: No tick mark
                                             1: Leave space, but no tick
                                             2: Use a tick mark
                                             3: Use a tick mark and tick it.
            int           font            Control the font usage
                                             0: Topaz80
                                             1: Screen's font.
   Returns: struct MenuItem *             Pointer to built MenuItem

   Builds a MenuItem structure from the supplied information. Positioning
   and formatiing is automatic using the font of the screen supplied or
   Workbench. By setting `type' to 1 and supplying a MenuItem rather than
   a Menu, this will create a sub-menu.
   
   04.03.92 V1.03 Added extra pixel to Y-spacing
*/
struct MenuItem *BuildMenuItem(struct Screen *scrn,
                               int           type,
                               APTR          *parent,
                               char          *text,
                               char          altkey,
                               int           fpen,
                               int           bpen,
                               int           check,
                               int           font)
{
   struct Menu       *menu;
   struct MenuItem   *menuitem,
                     *parent_item,
                     *p,
                     *q;
   struct IntuiText  *itext;
   struct Screen     WBscrn;
   int               width    = 0,
                     height   = 0;
                     
   /* Allocate space for menu item */
   menuitem = (struct MenuItem *)malloc(sizeof(struct MenuItem));
   if(menuitem == NULL)
      Die("BuildMenuItem(): Unable to allocate MenuItem memory.");
   
   /* Initialise to NULL in case no text specified */
   menuitem->ItemFill = NULL;
   
   /* If some text has been specified, build an IntuiText structure. */
   if(*text)
   {
      /* Allocate space */
      itext = menuitem->ItemFill
            = (struct IntuiText *)malloc(sizeof(struct IntuiText));
      if(itext==NULL)
         Die("BuildMenuItem(): Unable to allocate text memory.");
      
      /* Fill in the IntuiText structure */
      if(fpen==bpen)
      {
         fpen = 2;
         bpen = 1;
      }
      itext->FrontPen   = fpen;
      itext->BackPen    = bpen;
      itext->DrawMode   = COMPLEMENT;
      itext->LeftEdge   = (check) ? CHECKWIDTH : 0;
      itext->TopEdge    = 0;
      itext->ITextFont  = &STS_TOPAZ80;
      itext->IText      = text;
      itext->NextText   = NULL;
      
      /* Set up font, width & height */
      if(font)
      {
         if(scrn!=NULL) /* Screen specified */
         {
            width  = TextLength(&(scrn->RastPort), text, strlen(text)) + 4;
            height = scrn->RastPort.TxHeight + 1;  /* V1.03 */
         }
         else     /* Use workbench */
         {
            GetScreenData(&WBscrn, sizeof(struct Screen), 
                          WBENCHSCREEN, NULL);
            width  = TextLength(&(WBscrn.RastPort), text, strlen(text)) + 4;
            height = WBscrn.RastPort.TxHeight + 1; /* V1.03 */
         }
         itext->ITextFont = NULL;
      }
      else
      {
         width  = 8*strlen(text) + 4;
         height = 9;                               /* V1.03 */
      }
   }
   
   /* Modify width for checkmark and command key */
   if(check)  width += CHECKWIDTH;
   if(altkey) width += (COMMWIDTH + 16);
   
   /* Set up this menu item */
   menuitem->NextItem      = NULL;
   menuitem->LeftEdge      = 0;
   menuitem->TopEdge       = 0;  /* Will be modified if not first in list */
   menuitem->Width         = width;
   menuitem->Height        = height;
   menuitem->Flags         = ITEMENABLED|HIGHCOMP;
   menuitem->MutualExclude = 0;
   menuitem->SelectFill    = NULL;
   menuitem->Command       = altkey;
   menuitem->SubItem       = NULL;
   menuitem->NextSelect    = MENUNULL;

   /* Modify flags as appropriate */
   if(*text)      menuitem->Flags |= ITEMTEXT;
   if(altkey)     menuitem->Flags |= COMMSEQ;
   if(check >= 2) menuitem->Flags |= (CHECKIT|MENUTOGGLE);
   if(check >= 3) menuitem->Flags |= CHECKED;
   
   q = NULL;
   if(type==1) /* A menu subitem */
   {
      /* Step through parent menuitem's subitem list */
      parent_item = (struct MenuItem *)parent;
      for(p=parent_item->SubItem; p != NULL; p=p->NextItem)
      {
         if(p->Width < width)
            p->Width = width;
         else
            if(width) width = p->Width;
         q=p;
      }
      /* Modify position of hitbox */
      menuitem->LeftEdge = (int)(3 * parent_item->Width / 4); /* * parent_item->Height; */
      menuitem->TopEdge  = -1;
   }
   else        /* A menu item */
   {
      /* Step through parent menu's item list */
      menu = (struct Menu *)parent;
      for(p=menu->FirstItem; p != NULL; p=p->NextItem)
      {
         if(p->Width < width)
            p->Width = width;
         else
            if(width) width = p->Width;
         q=p;
      }
   }
   
   /* Update width of this item */
   menuitem->Width = width;
   
   /* Update top edge of this item */
   if(q!=NULL) menuitem->TopEdge = q->TopEdge + height;
   
   /* Link into menu (sub-)item list */
   if(q!=NULL)
   {
      q->NextItem = menuitem;
   }
   else
   {
      if(type==1)
         parent_item->SubItem = menuitem;
      else
         menu->FirstItem      = menuitem;
   }

   return(menuitem);
}

/***************************************************************************/
/*>MxMenu(struct Menu *parent, struct MenuItem *menuitem1, 
          struct MenuItem *menuitem2)
   -------------------------------------------------------
   Input:   struct Menu       *parent     Pointer to start of menu list
   I/O:     struct MenuItem   *menuitem1  Pointer to item or subitem
            struct MenuItem   *menuitem2  Pointer to item or subitem
   Returns: int                           0: Failure, 1: Success
            
   Makes two menu items, or subitems, mutually exclusive. The two 
   (sub-)items must be in the same group. All pairs which are to exclude 
   one another must be specified.
*/
int MxMenu(struct Menu *parent,
           struct MenuItem *menuitem1,
           struct MenuItem *menuitem2)
{
   struct Menu     *m;
   struct MenuItem *p,
                   *q,
                   *mxitem[2];
   int             found[2],
                   itemcount,
                   nfound;

   /* Step thorugh the menus */
   for(m=parent; m != NULL; m=m->NextMenu)
   {
      /* Step through items in this menu */
      for(p=m->FirstItem, itemcount=0, nfound=0; p != NULL;
          p=p->NextItem, itemcount++)
      {
         if(p==menuitem1 || p==menuitem2)
         {
            found[nfound]  = itemcount;
            mxitem[nfound] = p;
            if(++nfound == 2) break;
         }
      }
      if(nfound==2)
      {
         /* We've found both items */
         mxitem[0]->MutualExclude |= (1<<found[1]);
         mxitem[1]->MutualExclude |= (1<<found[0]);
         return(1);
      }
      
      /* We didn't find them in the items, so try the subitems */
      for(p=m->FirstItem; p != NULL; p=p->NextItem)
      {
         for(q=p->SubItem, itemcount=0, nfound=0; q != NULL;
             q=q->NextItem, itemcount++)
         {
            if(q==menuitem1 || q==menuitem2)
            {
               found[nfound]  = itemcount;
               mxitem[nfound] = q;
               if(++nfound == 2) break;
            }
         }
         if(nfound==2)
         {
            /* We've found both items */
            mxitem[0]->MutualExclude |= (1<<found[1]);
            mxitem[1]->MutualExclude |= (1<<found[0]);
            return(1);
         }
      }
   }
   /* Return failure */
   return(0);
}

/****************************************************************************/
/*>struct MenuItem *BuildImageMenu(int type, APTR *parent, USHORT *image_data,
                                   int xsize, int ysize, int depth, int col)
   ---------------------------------------------------------------------------
   Input:   int           type            0: item, 1: subitem
            APTR          *parent         Pointer to parent Menu (type = 0)
                                          or MenuItem (type = 1)
            USHORT        *image_data     Image data array
            int           xsize           Image width
            int           ysize           Image height
            int           depth           Image depth
            int           col             Column number
   Returns: struct MenuItem *             Pointer to built MenuItem

   Builds an image-based MenuItem structure from the supplied information.
   Positioning and formating is automatic based on the size of the image. 
   Multi-column menus may be created by specifying which column the image 
   should appear in. Normally this should be zero. Best results are obtained 
   by having all the image items in a group of identical size. If the images
   are not of the same size, their hit-boxes will all be set to the 
   dimension of the largest image. Mixing of images and text items within 
   a group is not yet fully supported. By setting type to 1 and supplying 
   a MenuItem rather than a Menu, this will create a sub-menu. 
   
   N.B. The image_data array must be placed in Chip RAM.    
*/
struct MenuItem *BuildImageMenu(int    type,
                                APTR   *parent,
                                USHORT *image_data,
                                int    xsize,
                                int    ysize,
                                int    depth,
                                int    col)
{
   struct Menu       *menu;
   struct MenuItem   *menuitem,
                     *parent_item,
                     *p,
                     *q;
   struct Image      *image;
   int               top,
                     height;
   
   
   /* Allocate space for menu item */
   menuitem = (struct MenuItem *)malloc(sizeof(struct MenuItem));
   if(menuitem == NULL)
      Die("BuildImageMenu(): Unable to allocate MenuItem memory.");
   
   /* Init to NULL in case no image has been specified */
   menuitem->ItemFill = NULL;
   
   /* If aimage specified, build Image structure */
   if(image_data)
   {
      /* Allocate space */
      image = menuitem->ItemFill
            = (struct Image *)malloc(sizeof(struct Image));
      if(image == NULL)
         Die("BuildImageMenu(): Unable to allocate Image memory.");
         
      /* Fill in Image structure */
      image->LeftEdge      = 0;
      image->TopEdge       = 0;
      image->Width         = xsize;
      image->Height        = ysize;
      image->Depth         = depth;
      image->ImageData     = image_data;
      image->PlanePick     = 0x0001;
      image->PlaneOnOff    = 0x0000;
      image->NextImage     = NULL;
   }
   
   /* Set up this menu item */
   menuitem->NextItem      = NULL;
   menuitem->LeftEdge      = 0;        /* These may get modified later...  */
   menuitem->TopEdge       = 0;
   menuitem->Width         = xsize;
   menuitem->Height        = ysize;
   menuitem->Flags         = ITEMENABLED | HIGHCOMP;
   menuitem->MutualExclude = 0;
   menuitem->SelectFill    = NULL;
   menuitem->Command       = '\0';
   menuitem->SubItem       = NULL;
   menuitem->NextSelect    = MENUNULL;
   
   /* Modify LeftEdge and TopEdge */
   q = NULL;
   if(type==1)       /* A menu subitem */
   {
      /* Step through parent menuitem's subitem list */
      parent_item = (struct MenuItem *)parent;
      for(p=parent_item->SubItem; p!=NULL; p=p->NextItem)
      {
         if(p->Width < xsize)
            p->Width = xsize;
         else if(xsize)
            xsize = p->Width;
         q = p;
      }
      
      /* Modify position of hitbox */
      menuitem->LeftEdge = (int)(3*parent_item->Width/4) + col * xsize;
      menuitem->TopEdge  = -1;
   }
   else              /* A menu item */
   {
      /* Step through parent menu's item list */
      menu = (struct Menu *)parent;
      for(p=menu->FirstItem; p!=NULL; p=p->NextItem)
      {
         if(p->Width < xsize)
            p->Width = xsize;
         else if(xsize)
            xsize = p->Width;
         q = p;
      }
   }
   
   /* Update width of this item */
   menuitem->Width = xsize;
   
   /*** Update top edge of this item ***/
   top    = -1;
   height =  0;
   /* Find highest value of TopEdge in this column */
   if(type==1)       /* A menu subitem */
   {
      for(p=parent_item->SubItem; p!=NULL; p=p->NextItem)
         if(p->LeftEdge == menuitem->LeftEdge && p->TopEdge >= top)
         {
            top    = p->TopEdge;
            height = p->Height;
         }
   }
   else              /* A menu item */
   {
      for(p=menu->FirstItem; p!=NULL; p=p->NextItem)
         if(p->LeftEdge == menuitem->LeftEdge && p->TopEdge >= top)
         {
            top    = p->TopEdge;
            height = p->Height;
         }
   }
   
   if(q!=NULL && height) menuitem->TopEdge = top + height + 1;
   
   /* Link into menu (sub-) item linked list */
   if(q!=NULL)
   {
      q->NextItem = menuitem;
   }
   else
   {
      if(type == 1)
         parent_item->SubItem = menuitem;
      else
         menu->FirstItem      = menuitem;
   }
   return(menuitem);
}
