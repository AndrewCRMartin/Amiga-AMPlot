/* Prototypes for functions defined in robust.c */
static double sign(double a,
                   double b);
int sort(int n,
         double *arrin);
static double rofunc(double b);
int medfit(double *X,
           double *Y,
           int ndata,
           double *a,
           double *b,
           double *abdev);
