/*
*/

y=5
address "AMPlot.1" draw 0 1 0 1
do x=0.1 to 1.0 by 0.1
   address "AMPlot.1" draw x y
   y = y+5
end
