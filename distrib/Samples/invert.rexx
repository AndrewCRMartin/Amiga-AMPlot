/* This ARexx script gets AMPlot2 to plot inverted versions of the
   current datasets.
*/
address "AMPlot.1"

/* Switch to xy and remove datapoint marks without replotting yet 
   (this will happen when we reset the bounds later on).
*/
autooff
xy
datapoint 1 0 0
datapoint 2 0 0
datapoint 3 0 0
datapoint 4 0 0
datapoint 5 0 0
datapoint 6 0 0
autoon

/* get the current bounds */
getvar 'YMIN' 'YMIN'
getvar 'XMIN' 'XMIN'
getvar 'XMAX' 'XMAX'
getvar 'YMAX' 'YMAX'

/* Get the number of datasets */
getvar NDSET numdset

/* Step through the datasets */
do j=1 to numdset
   /* Set the current dataset */
   dataset j

   /* Get the number of points in this dataset */
   getvar NDATA numdata

   /* Find the new min y since we will invert the graph */
   do i=1 to numdata
      getvar 'X' i 'X'
      getvar 'Y' i 'Y'
   
      my = 0-y
      if my < ymin then
         ymin = my
   end
end

/* Reset clean bounds to account for the new minimum y. This will
   automatically replot the graph.
*/
cbounds xmin xmax ymin ymax

/* Plot the inverted graph in pen 6 */
pen 6
do j=1 to numdset
   /* Set the current dataset */
   dataset j

   /* Get the number of points in this dataset */
   getvar NDATA numdata

   /* Find the x and y and plot inverted version */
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

endmacro
