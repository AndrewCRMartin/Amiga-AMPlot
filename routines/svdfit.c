/***************************************************************************

   Program:    
   File:       svdfit.c
   
   Version:    V1.0
   Date:       06.02.91
   Function:   Linear Regression Fitting
   
   Copyright:  SciTech Software 1991
   Author:     Andrew C. R. Martin
   Address:    SciTech Software
               23, Stag Leys,
               Ashtead,
               Surrey,
               KT21 2TD.
   Phone:      +44 (0372) 275775
   EMail:      UUCP: cbmuk!cbmuka!scitec!amartin
               JANET: andrew@uk.ac.ox.biop
               
   Translated and adapted from Numerical Recipes
   
****************************************************************************

   This program is not in the public domain, but it may be freely copied
   and distributed for no charge providing this header is included.
   The code may be modified as required, but any modifications must be
   documented so that the person responsible can be identified. If someone
   else breaks this code, I don't want to be blamed for code that does not
   work! The code may not be sold commercially without prior permission from
   the author, although it may be given away free with commercial products,
   providing it is made clear that this program is free and that the source
   code is provided with the program.

****************************************************************************

   Description:
   ============
   Performs linear regression of polynomials by Singular Value Decomposition

****************************************************************************

   Usage:
   ======
   svdfit(x,y,sig,ndata,a,ma,u,v,w,mp,np,chisq)
   Input:   double    *x       X data
                     *y       Y data
                     *sig     Standard deviations (1.0 if unknown)
                              = (double *)malloc(MAXPOINTS * sizeof(double));
            int      ndata    Number of data points
                     ma       Polynomial degree
                     mp       Max number of points (MAXPOINTS)
                     np       Max polynomial degree (MAXPOLY)
   Output:  double    *a       Array of multipliers for powers of x
                              = (double *)malloc(MAXPOLY * sizeof(double));
            double    *chisq   Returned Chi^2
            double    **u      U matrix
                              = (double **)malloc(MAXPOINTS * sizeof(double *));
                              for(j=0;j<MAXPOINTS;j++)
                                 u[j]=(double *)malloc(MAXPOLY*sizeof(double));
                     **v      V matrix
                              = (double **)malloc(MAXPOLY * sizeof(double *));
                              for(j=0;j<MAXPOLY;j++)
                                 v[j]=(double *)malloc(MAXPOLY*sizeof(double));
                     *w       W array
                              = (double *)malloc(MAXPOLY * sizeof(double));



   funcs(x,p,np)
   Input:   double    x        Value of x
            int      np       Polynomial degree
   Output:  double    *p       Array of returned values
   
   Sets up an array p for the function over np polynomial degrees
   The function is y = a + bx + cx^2 + dx^3 + ... 
   so p contains 1,x,x^2,x^3,...
   This routine may be changed to evaluate different functions
   


   expand(p,a,n,z)
   Input:   double    *p       Array of polynomial functions from funcs()
                     *a       Array of multipliers from svdfit()
            int      n        Polynomial degree
   Output:           *z       Returned estimate for y from evaluating the function
   
   Expands the function defined by the array of values in p




The following routines are for internal use only:
   svdcmp(a,m,n,mp,np,w,v)
   svbksb(u,w,v,m,n,mp,np,b,x)

****************************************************************************

   Revision History:
   =================
   11.12.26 Function definitions in ANSI style: return types given (int
            where there was none), parameters declared in the list

***************************************************************************/



#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#ifdef FPU
#include <m68881.h>
#endif

#ifndef TRUE
#define TRUE 1
#define FALSE 0
#endif

#define NMAX 1000
#define MMAX 50
#define TOL 0.00001

static double far SVD_b[NMAX], /* These are external so not placed on the stack */
                  SVD_afunc[MMAX];



/*****************************************************************************/
/* Prototypes
*/
double sign(double a, double b);
int expand(double *p, double *a, int n, double *z);
int svdfit(double *x, double *y, double *sig, int ndata, double *a, int ma, 
           double **u, double **v, double *w, int mp, int np, double *chisq);
int funcs(double x, double *p, int np);
int svdcmp(double **a, int m, int n, int mp, int np, double *w, double **v);
int svbksb(double **u, double *w, double **v, int m, int n, int mp, int np, 
           double *b, double *x);

/*****************************************************************************/
int svdfit(double *x, double *y, double *sig, int ndata, double *a, int ma, 
           double **u, double **v, double *w, int mp, int np, double *chisq)
{
   double tmp,
         wmax,
         thresh,
         sum;
   int   i,j;
   
   
   for(i=0;i<10;i++) for(j=0;j<10;j++) u[i][j]=0.0;

   for(i=1;i<=ndata;i++)
   {
      funcs(x[i-1],SVD_afunc,ma);
      tmp=1.0/sig[i-1];
      for(j=1;j<=ma;j++)
         u[i-1][j-1]=SVD_afunc[j-1]*tmp;
      SVD_b[i-1]=y[i-1]*tmp;
   }
   svdcmp(u,ndata,ma,mp,np,w,v);

   wmax=0.0;
   for(i=1;i<=ma;i++)
      if(w[i-1]>wmax) wmax = w[i-1];
   thresh=TOL*wmax;

   for(i=1;i<=ma;i++)
      if(w[i-1]<thresh) w[i-1] = 0.0;
   svbksb(u,w,v,ndata,ma,mp,np,SVD_b,a);

   *chisq=0.0;
   for(i=1;i<=ndata;i++)
   {
      funcs(x[i-1],SVD_afunc,ma);
      sum=0.0;
      for(j=1;j<=ma;j++)
         sum += (a[j-1]*SVD_afunc[j-1]);
      *chisq += (((y[i-1]-sum)/sig[i-1])*((y[i-1]-sum)/sig[i-1]));
   }
   return(0);
}

/*****************************************************************************/
int funcs(double x, double *p, int np)
{
   int j;
   p[0]=1.0;
   for(j=1;j<np;j++)
      p[j]=p[j-1]*x;
   return(0);
}
/*****************************************************************************/
#define NNMAX 100
static double far SVD_rv1[NNMAX];

int svdcmp(double **a, int m, int n, int mp, int np, double *w, double **v)
{
   double g,
         scale,anorm,s,f,h,c,x,y,z;
   int   i,j,l,k,its,nm,jj;
   
   if(m<n)
   {
      printf("Error==> svdcmp() A must be augmented with extra zero rows\n");
      return(1);
   }
   g=0.0;
   scale=0.0;
   anorm=0.0;
   for(i=1;i<=n;i++)
   {
      l=i+1;
      SVD_rv1[i-1]=scale*g;
      g=0.0;
      s=0.0;
      scale=0.0;
      if(i<=m)
      {
         for(k=i;k<=m;k++)
            scale+=abs(a[k-1][i-1]);
         if(scale!=0.0)
         {
            for(k=i;k<=m;k++)
            {
               a[k-1][i-1] /= scale;
               s += (a[k-1][i-1]*a[k-1][i-1]);
            }
            f=a[i-1][i-1];
            g= -sign(sqrt(s),f);
            h=f*g-s;
            a[i-1][i-1]=f-g;
            if(i!=n)
            {
               for(j=l;j<=n;j++)
               {
                  s=0.0;
                  for(k=i;k<=m;k++)
                     s += (a[k-1][i-1]*a[k-1][j-1]);
                  f=s/h;
                  for(k=i;k<=m;k++)
                     a[k-1][j-1] += (f*a[k-1][i-1]);
               }
            }
            for(k=i;k<=m;k++)
               a[k-1][i-1] *= scale;
         }
      }
      w[i-1]=scale*g;
      g=0.0;
      s=0.0;
      scale=0.0;
      if((i<=m)&&(i!=n))
      {
         for(k=l;k<=n;k++)
            scale += abs(a[i-1][k-1]);
         if(scale != 0.0)
         {
            for(k=l;k<=n;k++)
            {
               a[i-1][k-1] /= scale;
               s += (a[i-1][k-1]*a[i-1][k-1]);
            }
            f=a[i-1][l-1];
            g= -sign(sqrt(s),f);
            h=f*g-s;
            a[i-1][l-1]=f-g;
            for(k=l;k<=n;k++)
               SVD_rv1[k-1]=a[i-1][k-1]/h;
            if(i!=m)
            {
               for(j=l;j<=m;j++)
               {
                  s=0.0;
                  for(k=l;k<=n;k++)
                     s += (a[j-1][k-1]*a[i-1][k-1]);
                  for(k=l;k<=n;k++)
                     a[j-1][k-1] += (s*SVD_rv1[k-1]);
               }
            }
            for(k=l;k<=n;k++)
               a[i-1][k-1] *= scale;
         }
      }
      anorm = max(anorm,(abs(w[i-1])+abs(SVD_rv1[i-1])));
   }
   for(i=n;i>=1;i--)
   {
      if(i<n)
      {
         if(g!=0.0)
         {
            for(j=l;j<=n;j++)
               v[j-1][i-1]=(a[i-1][j-1]/a[i-1][l-1])/g;
            for(j=l;j<=n;j++)
            {
               s=0.0;
               for(k=l;k<=n;k++)
                  s += (a[i-1][k-1]*v[k-1][j-1]);
               for(k=l;k<=n;k++)
                  v[k-1][j-1] += (s*v[k-1][i-1]);
            }
         }
         for(j=l;j<=n;j++)
         {
            v[i-1][j-1]=0.0;
            v[j-1][i-1]=0.0;
         }
      }
      v[i-1][i-1]=1.0;
      g=SVD_rv1[i-1];
      l=i;
   }
   for(i=n;i>=1;i--)
   {
      l=i+1;
      g=w[i-1];
      if(i<n)
         for(j=l;j<=n;j++)
            a[i-1][j-1]=0.0;
      if(g!=0.0)
      {
         g=1.0/g;
         if(i!=n)
         {
            for(j=l;j<=n;j++)
            {
               s=0.0;
               for(k=l;k<=m;k++)
                  s += (a[k-1][i-1]*a[k-1][j-1]);
               f=(s/a[i-1][i-1])*g;
               for(k=i;k<=m;k++)
                  a[k-1][j-1] += (f*a[k-1][i-1]);
            }
         }
         for(j=i;j<=m;j++)
            a[j-1][i-1] *= g;
      }
      else
      {
         for(j=i;j<=m;j++)
            a[j-1][i-1]=0.0;
      }
      (a[i-1][i-1])++;
   }
   for(k=n;k>=1;k--)
   {
      for(its=0;its<30;its++)
      {
         for(l=k;l>=1;l--)
         {
            nm=l-1;
            if((abs(SVD_rv1[l-1])+anorm)==anorm)
               goto jump2;
            if((abs(w[nm-1])+anorm)==anorm)
               goto jump1;
         }
jump1:   c=0.0;
         s=1.0;
         for(i=l;i<=k;i++)
         {
            f=s*SVD_rv1[i-1];
            if((abs(f)+anorm)!=anorm)
            {
               g=w[i-1];
               h=sqrt(f*f+g*g);
               w[i-1]=h;
               h=1.0/h;
               c=(g*h);
               s= -(f*h);
               for(j=1;j<=m;j++)
               {
                  y=a[j-1][nm-1];
                  z=a[j-1][i-1];
                  a[j-1][nm-1]=(y*c)+(z*s);
                  a[j-1][i-1]= -(y*s)+(z*c);
               }
            }
         }
jump2:   z=w[k-1];
         if(l==k)
         {
            if(z<0.0)
            {
               w[k-1]= -z;
               for(j=1;j<=n;j++)
                  v[j-1][k-1] = -v[j-1][k-1];
            }
            goto jump3;
         }
         /* No convergence, so shift bottom 2-by-2 minor */
         if(its>=30)printf("No convergence in 30 iterations\n");
         x=w[l-1];
         nm=k-1;
         y=w[nm-1];
         g=SVD_rv1[nm-1];
         h=SVD_rv1[k-1];
         f=((y-z)*(y+z)+(g-h)*(g+h))/(2.0*h*y);
         g=sqrt(f*f+1.0);
         f=((x-z)*(x+z)+h*((y/(f+sign(g,f)))-h))/x;
         c=1.0;
         s=1.0;
         for(j=l;j<=nm;j++)
         {
            i=j+1;
            g=SVD_rv1[i-1];
            y=w[i-1];
            h=s*g;
            g *= c;
            z=sqrt(f*f+h*h);
            SVD_rv1[j-1]=z;
            c=f/z;
            s=h/z;
            f=(x*c)+(g*s);
            g= -(x*s)+(g*c);
            h=y*s;
            y *= c;
            for(jj=1;jj<=n;jj++)
            {
               x=v[jj-1][j-1];
               z=v[jj-1][i-1];
               v[jj-1][j-1]=(x*c)+(z*s);
               v[jj-1][i-1]= -(x*s)+(z*c);
            }
            z=sqrt(f*f+h*h);
            w[j-1]=z;
            if(z!=0.0)
            {
               z=1.0/z;
               c=f*z;
               s=h*z;
            }
            f=(c*g)+(s*y);
            x= -(s*g)+(c*y);
            for(jj=1;jj<=m;jj++)
            {
               y=a[jj-1][j-1];
               z=a[jj-1][i-1];
               a[jj-1][j-1]=(y*c)+(z*s);
               a[jj-1][i-1]= -(y*s)+(z*c);
            }
         }
         SVD_rv1[l-1]=0.0;
         SVD_rv1[k-1]=f;
         w[k-1]=x;
      }
jump3: ;
   }
   return(0);
}

/*****************************************************************************/
static double far SVD_tmp[NNMAX];

int svbksb(double **u, double *w, double **v, int m, int n, int mp, int np, 
           double *b, double *x)
{
   int j,i,jj;
   double s;

   for(j=1;j<=n;j++)
   {
      s=0.0;
      if(w[j-1]!=0.0)
      {
         for(i=1;i<=m;i++)
            s += (u[i-1][j-1]*b[i-1]);
         s /= w[j-1];
      }
      SVD_tmp[j-1]=s;
   }
   for(j=1;j<=n;j++)
   {
      s=0.0;
      for(jj=1;jj<=n;jj++)
         s += (v[j-1][jj-1]*SVD_tmp[jj-1]);
      x[j-1]=s;
   }
   return(0);
}



/*****************************************************************************/
int expand(double *p, double *a, int n, double *z)
{
   int j;
   
   *z=0;
   for(j=0;j<n;j++)
      *z += p[j] * a[j];

   return 0;
}

