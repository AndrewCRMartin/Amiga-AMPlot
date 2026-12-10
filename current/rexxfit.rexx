/* ARexx macro for AMPlot fitting to fit a general polynomial.
*/
x  = getclip('AMPLOTX')
np = getclip('AMPLOTNP')

address "AMPlot.1"

pen 2

P.1 = 1.0
do j=2 to np
   k   = j-1
   P.j = P.k * x
end

say '>>>>>> x = ' x
do j=1 to np
   SETVAR P.j
   say '           ' P.j
end

