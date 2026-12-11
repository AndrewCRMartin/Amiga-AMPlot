/* Prototypes for functions defined in Plots.c */
int SetScaling(int force);
int DoPlot(int destination,
           struct FileHandle *fh);
int LineGraph(int dest,
              struct FileHandle *fh);
int ScatterGraph(int dest,
                 struct FileHandle *fh);
int DoGraphTitle(int dest,
                 struct FileHandle *fh);
int DoErrorBars(int dest,
                struct FileHandle *fh,
                int barchart);
int DoExtraLabels(int dest,
                  struct FileHandle *fh);
int DoDPMarks(int dest,
              struct FileHandle *fh);
double alog(double x);
int DoFitting(int dest,
              struct FileHandle *fh);
int WriteFitDue(int rexx);
char *FitFile(int rexx);
unsigned long FitSignature(int rexx);
int DoLineKey(int dest,
              struct FileHandle *fh);
int DoSmooth(int dest,
             struct FileHandle *fh);
int DoRobust(int dest,
             struct FileHandle *fh);
int CheckIDCMP(struct Window *wind);
int DoSVDFit(int dest,
             struct FileHandle *fh,
             int np,
             double tol,
             char *write,
             void (*Func)(double xf, double *pf, int nf));
int WriteFitInfo(struct FileHandle *Fh,
                 int dsetnum,
                 double *coef,
                 double **v,
                 int ma,
                 double *w);
