/* Test to draw something from Rexx alone
*/
address "AMPlot.1"
empty 0 10 0 10
draw 5 5 5 5
do i=1 to 5
   pen 1
   draw 5+i 5-i 5+i 5-i
   draw 5-i 5-i
   pen 2
   draw 5+i 5-i 5+i 5-i
   draw 5+i 5+i
end