#include <stdio.h>
#include <math.h>

#ifndef TRUE
#define TRUE 1
#define FALSE 0
#endif

/***************************************************************************/
/*>double trueangle(double opp, double adj)
   ----------------------------------------
   This routine returns the true angle (between 0 and 2PI) given the 
   opposite and adjacent, taking account of positive and negative distances.
   
   17.06.92 Adapted from *old* version
*/
double trueangle(double opp, double adj)
{
   double theta;
   
   if(adj==0.0)
   {
      if(opp > 0.0) theta = PI/2.0;
      else          theta = 3*PI/2.0;
   }
   else
   {
      theta = atan(opp/adj);
      if(opp<0.0 && adj>0.0) theta += (2*PI);
      if(adj<0.0) theta += PI;
   }
   return(theta);
}


/***************************************************************************/
int main(void)
{
   double ang1,
          ang2,
          slope,
          yoff,
          x1,y1,x2,y2;
          
   printf("Enter wedge angle 1 (degrees): ");
   scanf("%lf",&ang1);
   ang1 *= (PI/180.0);

   printf("Enter wedge angle 2 (degrees): ");
   scanf("%lf",&ang2);
   ang2 *= (PI/180.0);

   printf("Enter line slope (m): ");
   scanf("%lf",&slope);
   
   printf("Enter line offset (c): ");
   scanf("%lf",&yoff);
   
   if(WedgeClip(0.0, 0.0, 100.0, slope, yoff, ang1, ang2, &x1, &y1, &x2, &y2))
      printf("Line %f %f %f %f\n",x1,y1,x2,y2);
   else
      printf("Out of bounds\n");
   
   return(0);
}


/***************************************************************************/
/*>WedgeClip(double xc, double yc, double r, double m, double c, 
             double alpha1, double alpha2, double *x1, double *y1, 
             double *x2, double *y2)
   ---------------------------------------------------------------
   Given the centre of a wedge (xc, yc), its radius (r), and boundary angles
   (alpha1, alpha2) and a line's slope (m) and y-offset (c), outputs the
   coordinates of the ends of the line clipped by the wedge. Returns 1 if
   OK, 0 if the line doesn't pass through the wedge.
   FUDGE is defined to account for rounding errors.
   If m is -9999.0, this is treated as a special case for vertical lines
   and c is the x-offset. This is done by rotating the input angles through
   -PI/2, treating the lines as horizontal then rotating the resulting
   coordinates back by PI/2.
   24.06.92 Original
*/
#define FUDGE 0.00001
int WedgeClip(double xc,          /* Centre of circle                          */
              double yc,
              double r,           /* Radius of circle                          */
              double m,           /* Slope of line                             */
              double c,           /* y-offset of line                          */
              double alpha1,      /* Start angle                               */
              double alpha2,      /* End angle                                 */
              double *x1,         /* End of clipped line                       */
              double *y1,
              double *x2,
              double *y2)
{
   double   g1,               /* Slope of radius at alpha1                 */
            g2,               /* Slope of radius at alpha2                 */
            xl1,  yl1,        /* Intersect of line with radius at alpha1   */
            xl2,  yl2,        /* Intersect of line with radius at alpha2   */
            xc1,  yc1,        /* Intersect of line with circle             */
            xc2,  yc2,
            r2,               /* Radius squared                            */
            angle,            /* Used to check intersect validity          */
            sqterm;           /* sqrt term in the solve quadratic          */
   int      ok[4],            /* Flags for valid intersects                */
            nvalid,
            j,
            done,
            special=FALSE;    /* Flag for vertical lines                   */
   
   /* Return if angles identical */
   if(alpha1 > alpha2-FUDGE && alpha1 < alpha2+FUDGE) return(0);

   /* Fix angles to be between 0 and 2PI */
   while(alpha1 >= 2.0 * PI)  alpha1 -= (2.0*PI);
   while(alpha2 >= 2.0 * PI)  alpha2 -= (2.0*PI);
   while(alpha1 < 0.0)        alpha1 += (2.0*PI);
   while(alpha2 < 0.0)        alpha2 += (2.0*PI);

   /* Start off assuming all intersects are valid  */
   ok[0] = ok[1] = ok[2] = ok[3] = TRUE;
   
   /* If m is -9999.0, we treat this as vertical lines   */
   if(m == -9999.0)
   {
      special = TRUE;
      
      alpha1 -= PI/2.0;
      if(alpha1 < 0.0) alpha1 += (2.0 * PI);
      alpha2 -= PI/2.0;
      if(alpha2 < 0.0) alpha2 += (2.0 * PI);
      
      m = 0.0;
   }
   
   g1 = sin(alpha1) / cos(alpha1);
   g2 = sin(alpha2) / cos(alpha2);

   /* Check these are valid i.e. the line will intersect with the radii
      at some point.
   */
   if(g1 > m-FUDGE && g1 < m+FUDGE) ok[0] = FALSE;
   if(g2 > m-FUDGE && g2 < m+FUDGE) ok[1] = FALSE;
   
   r2 = r * r;
   
   if(ok[0])   /* Intersect of line with radius at alpha 1  */
   {
      xl1 = c        / (g1 - m);
      yl1 = (g1 * c) / (g1 - m);
   }
   
   if(ok[1])   /* Intersect of line with radius at alpha 2  */
   {
      xl2 = c        / (g2 - m);
      yl2 = (g2 * c) / (g2 - m);
   }
   
   /* First intersect of line with circle       */
   sqterm = 4.0 * ((m*m*c*c) - ((m*m+1) * (c*c - r*r)));
   sqterm = sqrt(sqterm);
   xc1 = ((-2.0 * m * c) + sqterm) / ((2.0 * m * m) + 2.0);
   yc1 = m * xc1 + c;
   
   /* Second intersect of line with circle      */
   xc2 = ((-2.0 * m * c) - sqterm) / ((2.0 * m * m) + 2.0);
   yc2 = m * xc2 + c;
   
/*** We now have 4 intersects, only 2 of which can be valid ***/
   
   /* Radius intersects are invalid if distance greater than radius */
   if(ok[0])
      if((xl1 * xl1) + (yl1 * yl1) > r2-FUDGE) ok[0] = FALSE;
   if(ok[1])
      if((xl2 * xl2) + (yl2 * yl2) > r2-FUDGE) ok[1] = FALSE;

   /* The intersects are invalid if their angles are outside the range 
      of alpha1 and alpha2
   */
   if(ok[0])
   {
      if(xl1 != 0.0 || yl1 != 0.0)
      {
         angle = trueangle(yl1,xl1);
         if(alpha1 < alpha2)
         {
            if(angle < (alpha1-FUDGE) || angle > (alpha2+FUDGE)) ok[0] = FALSE;
         }
         else
         {
            if(angle < (alpha1-FUDGE) && angle > (alpha2+FUDGE)) ok[0] = FALSE;
         }
      }
   }
   
   if(ok[1])
   {
      if(xl2 != 0.0 || yl2 != 0.0)
      {
         angle = trueangle(yl2,xl2);
         if(alpha1 < alpha2)
         {
            if(angle < (alpha1-FUDGE) || angle > (alpha2+FUDGE)) ok[1] = FALSE;
         }
         else
         {
            if(angle < (alpha1-FUDGE) && angle > (alpha2+FUDGE)) ok[1] = FALSE;
         }
      }
   }
   
   angle = trueangle(yc1,xc1);
   if(alpha1 < alpha2)
   {
      if(angle < (alpha1-FUDGE) || angle > (alpha2+FUDGE)) ok[2] = FALSE;
   }
   else
   {
      if(angle < (alpha1-FUDGE) && angle > (alpha2+FUDGE)) ok[2] = FALSE;
   }
   
   angle = trueangle(yc2,xc2);
   if(alpha1 < alpha2)
   {
      if(angle < (alpha1-FUDGE) || angle > (alpha2+FUDGE)) ok[3] = FALSE;
   }
   else
   {
      if(angle < (alpha1-FUDGE) && angle > (alpha2+FUDGE)) ok[3] = FALSE;
   }
   
   /* Check the number of valid intersects */
   for(j=0, nvalid = 0; j<4; j++) if(ok[j]) nvalid++;

   /* Set coordinates depending on number of valid intersects  */
   if(nvalid == 2)         /* Standard case  */
   {
      done = FALSE;
      for(j=0; j<4; j++)
      {
         if(done)
         {
            if(ok[j])
            {
               switch(j)
               {
               case 0:
                  *x2 = xl1;
                  *y2 = yl1;
                  break;
               case 1:
                  *x2 = xl2;
                  *y2 = yl2;
                  break;
               case 2:
                  *x2 = xc1;
                  *y2 = yc1;
                  break;
               case 3:
                  *x2 = xc2;
                  *y2 = yc2;
                  break;
               default:
                  break;
               }
            }
         }
         else
         {
            if(ok[j])
            {
               switch(j)
               {
               case 0:
                  *x1 = xl1;
                  *y1 = yl1;
                  break;
               case 1:
                  *x1 = xl2;
                  *y1 = yl2;
                  break;
               case 2:
                  *x1 = xc1;
                  *y1 = yc1;
                  break;
               case 3:
                  *x1 = xc2;
                  *y1 = yc2;
                  break;
               default:
                  break;
               }
               done = TRUE;
            }
         }
      }
   }
   else if(nvalid == 3)    /* Special case: either line through centre of  */
   {                       /* circle, or through radius/circle intersect.  */
      if(xl1 > (xl2-FUDGE) && xl1 < (xl2+FUDGE) &&
         yl1 > (yl2-FUDGE) && yl1 < (yl2+FUDGE))
      {
         /* Line through centre */
         *x1 = 0.0;
         *y1 = 0.0;
         if(ok[2])
         {
            *x2 = xc1;
            *y2 = yc1;
         }
         else
         {
            *x2 = xc2;
            *y2 = yc2;
         }
      }
      else
      {
         /* Line though radius/circle intersect, so discard the circle
            intersect
         */
         *x1 = xl1;
         *y1 = yl1;
         *x2 = xl2;
         *y2 = yl2;
      }
   }
   else                    /* Line doesn't intersect wedge                 */
   {
      return(0);
   }
   
   /* Just return, if the line is just a point */
   if(((*x1 - *x2) * (*x1 - *x2) + (*y1 - *y2) * (*y1 - *y2)) < FUDGE) return(0);


   /* If we've got vertical lines, rotate the coords back by PI/2 */
   if(special)
   {
      double temp;
      
      temp = *x1;
      *x1  = -1.0 * (*y1);
      *y1  = temp;

      temp = *x2;
      *x2  = -1.0 * (*y2);
      *y2  = temp;
   }

   /* Modify the coordinates by the specified centre */
   *x1 += xc;  *y1 += yc;
   *x2 += xc;  *y2 += yc;
   
   return(1);
}
   
