/* Sample program to get the number of points from AMPlot
*/
address "AMPlot.1"

getvar NDATA numdata
say "Number of data points = " numdata

do i=1 to numdata
   getvar 'X' i 'X'
   getvar 'Y' i 'Y'
   if i = 1 then
      draw numdata-x y numdata-x y
   else
      draw numdata-x y
end
