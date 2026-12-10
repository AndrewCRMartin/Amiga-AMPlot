/* Prototypes for functions defined in messages.c */
int CreateMessageWindow(struct Screen *scrn,
                        char *title,
                        char *portname,
                        int left,
                        int top,
                        int width,
                        int height);
int RemoveMessageWindow(void);
int WriteMessage(char *text);
