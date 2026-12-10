/* ARexx script to plot sin(x), cos(x) and tan(x) with AMPlot2

   N.B. This script requires the public domain rexxmathlib.library
*/
addlib('rexxmathlib.library',0,-30,0)
address "AMPlot.1"

/* Set up the graph */
PI = 4.0 * atan(1.0)
empty 0.0 360.0 '-1.0' 1.0
autooff
ticks 45.0 0.5
precision 0 1
fzero
boxed
title "'Trigonometric Functions'" 180 1.05
xlabel "'Angle'"
ylabel "'Trig. Value'"
replot

/* Sin */
draw 0.0 0.0 0.0 0.0
do i=0.0 to 360.0 by 10.0
   x = i * PI / 180.0
   y = sin(x)
   draw i y 
end

/* Cos */
draw 0.0 0.0 0.0 0.0
do i=0.0 to 360.0 by 10.0
   x = i * PI / 180.0
   y = cos(x)
   draw i y 
end

/* Tan */
draw 0.0 0.0 0.0 0.0
inbounds = 1
do i=0.0 to 360.0
   x = i * PI / 180.0
   y = tan(x)
   if abs(y)>1 then
      inbounds = 0
   if inbounds = 1 then
      draw i y
   if abs(y)<=1 then do
      inbounds = 1
      draw i y i y
   end
end

endmacro
