/* Prototypes for functions defined in commands.c */
int process_command(char *buffer,
                    DATASET *current_data,
                    int *newdata,
                    int *ndata);
int CacheBarlabel(int labnum,
                  char *text);
int CacheKeytext(int labnum,
                 char *text);
int InitParser(void);
