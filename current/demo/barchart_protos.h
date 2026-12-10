/* Prototypes for functions defined in barchart.c */
int BarGraph(int dest,
             struct FileHandle *fh);
int doBar(int dest,
          struct FileHandle *fh,
          double x1,
          double y1,
          double x2,
          double y2,
          int PlotNum,
          int pen);
int FindBarDataset(double x,
                   double y);
