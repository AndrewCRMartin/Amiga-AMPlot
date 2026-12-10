/* Prototypes for functions defined in messages.c */
int CreateMessageWindow(struct Screen *scrn,
                        char *title,
                        char *portname,
                        int left,
                        int top,
                        int width,
                        int height);
int RemoveMessageWindow(void);
#ifdef __linux__
int MoveMessageWindow(int left, int top);   /* 10.12.26 */
#endif
int WriteMessage(char *text);
