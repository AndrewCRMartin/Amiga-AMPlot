/* Prototypes for functions defined in Plotting.c */
int AMMove(int dest,
           struct FileHandle *fh,
           double x,
           double y);
int AMDraw(int dest,
           struct FileHandle *fh,
           double x,
           double y);
int AMSetPen(int dest,
             struct FileHandle *fh,
             int pen);
int AMLine(int dest,
           struct FileHandle *fh,
           double x1,
           double y1,
           double x2,
           double y2);
int AMCTText(int dest,
             struct FileHandle *fh,
             double x,
             double y,
             char *text);
int AMCBText(int dest,
             struct FileHandle *fh,
             double x,
             double y,
             char *text);
int AMRText(int dest,
            struct FileHandle *fh,
            double x,
            double y,
            double offset,
            char *text);
int AMText(int dest,
           struct FileHandle *fh,
           double x,
           double y,
           char *text);
int AMCText(int dest,
            struct FileHandle *fh,
            double x,
            double y,
            char *text);
int AMSetFont(int dest,
              struct FileHandle *fh,
              STATICTEXT *stext);
int AMYTitle(int dest,
             struct FileHandle *fh,
             double x,
             double y,
             char *text);
char *ftostr(char *str,
             int maxlen,
             double x,
             int precision);
int AMSetLineStyle(int dest,
                   struct FileHandle *fh,
                   int style);
int AMDPMark(int dest,
             struct FileHandle *fh,
             double x,
             double y,
             int mark);
char *SimplifyText(char *string);
int ScreenMark(struct RastPort *RasP,
               int xscreen,
               int yscreen,
               int mark,
               double dpsize);
int AMInitPlot(int dest,
               struct FileHandle *fh,
               double xsize,
               double ysize,
               double xoff,
               double yoff);
int AMEndPlot(int dest,
              struct FileHandle *fh);
int PSMark(double x,
           double y,
           int mark,
           double dpsize);
int AMEndLine(int dest,
              struct FIleHandle *fh);
int DataToScreen(double x,
                 double y,
                 int *xs,
                 int *ys);
int AMSetPattern(int dest,
                 struct FileHandle *fh,
                 int pattern);
int AMRect(int dest,
           struct FileHandle *fh,
           double x1,
           double y1,
           double x2,
           double y2,
           int pattern,
           int pen);
int ScreenArc(struct RastPort *RasP,
              int xc,
              int yc,
              int size,
              double start,
              double end,
              int close);
int ScreenFillArc(struct RastPort *RasP,
                  int xc,
                  int yc,
                  int size,
                  double start,
                  double end);
int CalcWedgeBounds(double xcent,
                    double ycent,
                    double size,
                    double startangle,
                    double endangle,
                    double *x1,
                    double *y1,
                    double *x2,
                    double *y2);
int AMWedge(int dest,
            struct FileHandle *fh,
            double xcent,
            double ycent,
            double startangle,
            double endangle,
            int pattern);
int WedgeClip(double xc,
              double yc,
              double r,
              double m,
              double c,
              double alpha1,
              double alpha2,
              double *x1,
              double *y1,
              double *x2,
              double *y2);
void InstallDR2DFonts(void);
