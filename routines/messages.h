int CreateMessageWindow(struct Screen   *scrn,
                        char            *title,
                        char            *portname,
                        int             left,
                        int             top,
                        int             width,
                        int             height)
;
int RemoveMessageWindow(void)
;
int WriteMessage(char *text)
;
int WriteMessageNR(char *text)
;
int CreateKeyboardWindow(struct Screen   *scrn,
                         char            *title,
                         char            *portname,
                         int             left,
                         int             top,
                         int             width,
                         int             height)
;
int RemoveKeyboardWindow(void)
;
int ReadKybd(char  *prompt, 
             char  *text, 
             int   maxchar)
;
