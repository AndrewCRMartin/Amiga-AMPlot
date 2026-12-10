/* Sample program to get the number of points from AMPlot
*/
address "AMPlot.1"

getvar NDATA numdata
getvar NDSET numdset

/* get the current bounds */
getvar 'YMIN' 'YMIN'
getvar 'XMIN' 'XMIN'
getvar 'XMAX' 'XMAX'
getvar 'YMAX' 'YMAX'

/* Find the new min y */
do j=1 to numdset
   dataset j
   do i=1 to numdata
      getvar 'X' i 'X'
      getvar 'Y' i 'Y'

      my = 0-y
      if my < ymin then
         ymin = my
   end
end

/* reset the bounds */
cbounds xmin xmax ymin ymax

/* Plot the inverted graph */
pen 2
do j=1 to numdset
   dataset j
   do i=1 to numdata
      getvar 'X' i 'X'
      getvar 'Y' i 'Y'
      my = 0-y

      if i = 1 then
         draw x my x my
      else
         draw x my
   end
end
