/* Prototypes for functions defined in piechart.c */
double trueangle(double opp,
                 double adj);
int ScreenToPieData(int xscreen,
                    int yscreen,
                    double *ang,
                    double *dist);
int PieGraph(int dest,
             struct FileHandle *fh);
int Wedge(int dest,
          struct FileHandle *fh,
          double lastangle,
          double endangle,
          int pattern,
          int eject,
          int wedge);
int DoExtraPieLabels(int dest,
                     struct FileHandle *fh);
int DoPieKey(int dest,
             struct FileHandle *fh);
