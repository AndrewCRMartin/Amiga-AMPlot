CreateMessageWindow(struct Screen   *scrn,
                    char            *title,
                    char            *portname,
                    int             left,
                    int             top,
                    int             width,
                    int             height)
;
RemoveMessageWindow(void)
;
WriteMessage(char *text)
;
WriteMessageNR(char *text)
;
CreateKeyboardWindow(struct Screen   *scrn,
                     char            *title,
                     char            *portname,
                     int             left,
                     int             top,
                     int             width,
                     int             height)
;
RemoveKeyboardWindow(void)
;
ReadKybd(char  *prompt, 
         char  *text, 
         int   maxchar)
;
