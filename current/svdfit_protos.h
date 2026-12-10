/* Prototypes for functions defined in svdfit.c */
void funcs(double x,
           double *p,
           int np);
double expand(double *p,
              double *a,
              int n);
int svdfit(double *x,
           double *y,
           double *sig,
           int ndata,
           double tol,
           double *a,
           int ma,
           double **u,
           double **v,
           double *w,
           int mp,
           int np,
           double *chisq,
           void (*Func)(double xf, double *pf, int nf));
static int svdcmp(double **a,
                  int m,
                  int n,
                  int mp,
                  int np,
                  double *w,
                  double **v);
static int svbksb(double **u,
                  double *w,
                  double **v,
                  int m,
                  int n,
                  int mp,
                  int np,
                  double *b,
                  double *x);
/* 10.12.26 ACRM: declared, as they are called from plots.c */
int svdvar(double *v[], int ma, double *w, double *var);
int svdcov(double *v[], int ma, double *w, double *cvm[]);
static double sign(double a,
                   double b);
