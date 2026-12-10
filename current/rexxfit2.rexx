/* ARexx macro for AMPlot fitting to fit Legendre polynomials evaluated
   using the recurrence relation.
*/
x  = getclip('AMPLOTX')
np = getclip('AMPLOTNP')

address "AMPlot.1"

pen 2

P.1 = 1.0
P.2 = x

if np > 2 then do
   twox = 2.0 * x
   f2   = x
   d    = 1.0
   
   do j=3 to np
      f1  = d
      f2  = f2 + twox
      d   = d + 1.0
      k   = j-1
      l   = j-2
      P.j = (f2 * P.k - f1 * P.l) / d
   end
end

say '>>>>>> x = ' x
do j=1 to np
   SETVAR P.j
   say '           ' P.j
end

