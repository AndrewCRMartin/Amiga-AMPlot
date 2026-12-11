/* Prototypes for functions defined in requesters.c */
struct NewWindow *BuildAboutReq(struct Screen *scrn);
struct NewWindow *BuildPenReq(struct Screen *scrn);
struct NewWindow *BuildLineStyleReq(struct Screen *scrn);
struct NewWindow *BuildBarLabelsReq(struct Screen *scrn);
struct NewWindow *BuildFourierReq(struct Screen *scrn);
struct NewWindow *BuildKeyReq(struct Screen *scrn);
struct NewWindow *BuildRegressionReq(struct Screen *scrn);
struct NewWindow *BuildExtraLabelsReq(struct Screen *scrn);
struct NewWindow *BuildAxisLabelsReq(struct Screen *scrn);
struct NewWindow *BuildTitleReq(struct Screen *scrn);
struct NewWindow *BuildAxisTitlesReq(struct Screen *scrn);
struct NewWindow *BuildPieStyleReq(struct Screen *scrn);
struct NewWindow *BuildSetAxesReq(struct Screen *scrn);
struct NewWindow *BuildPaperReq(struct Screen *scrn);
struct NewWindow *BuildSetPensReq(struct Screen *scrn);
struct NewWindow *BuildBarStyleReq(struct Screen *scrn);
struct NewWindow *BuildRexxFitReq(struct Screen *scrn);
struct NewWindow *BuildFillReq(struct Screen *scrn);
int BuildAllWindows(struct Screen *scrn);
int FreeAllGadgets(void);
#ifdef __linux__
int HandleFontButton(struct Window *wind, struct Gadget *gadget); /* 10.12.26 */
#endif
