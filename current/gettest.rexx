/* Sample program to get the number of points from AMPlot
*/
address "AMPlot.1"

getvar NDATA numdata
say "Number of data points = " numdata

do i=1 to numdata
   getvar 'X' i 'X'
   getvar 'Y' i 'Y'
   say "Rexx has got x and y:    " x y
end
