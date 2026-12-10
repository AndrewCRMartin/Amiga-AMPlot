/* Prototypes for functions defined in axes.c */
int CalcBounds(double *xmin,
               double *xmax,
               double *ymin,
               double *ymax);
int RoundUp(double *value,
            double Size);
int RoundDown(double *value,
              double Size);
int CalcTicks(int usebuff,
              double *xtick,
              double *ytick,
              double *xsub,
              double *ysub);
int DrawAxes(int dest,
             struct FileHandle *fh,
             int parts);
int XAxisTitle(int dest,
               struct FileHandle *fh);
int YAxisTitle(int dest,
               struct FileHandle *fh);
int DrawXTick(int dest,
              struct FileHandle *fh,
              double x,
              double y,
              int ticknum);
int DrawYTick(int dest,
              struct FileHandle *fh,
              double x,
              double y);
int DrawXSub(int dest,
             struct FileHandle *fh,
             double x,
             double y,
             int special);
int DrawYSub(int dest,
             struct FileHandle *fh,
             double x,
             double y,
             int special);
