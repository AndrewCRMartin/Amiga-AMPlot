/* Prototypes for functions defined in Fonts.c */
int CorrectPSCase(STATICTEXT *stext);
int PS2AmigaFont(STATICTEXT *stext);
static int *GetFontSizes(char *fontname,
                         int *nsizes);
int FreeAmigaFonts(void);
int SetAmigaFont(struct Window *wind,
                 char *AmigaFont,
                 int ReqSize,
                 char *DefFont);
static struct TextFont *infontlist(char *name,
                                   int size);
