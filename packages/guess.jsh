# desc: guess the number from 1 to 100
rand n 1 100
let tries = 0
print I picked a number from 1 to 100. (q quits)
loop:
input g Your guess:
if $g == q then end
let tries = tries + 1
if $g < $n then print Higher!
if $g > $n then print Lower!
if $g != $n goto loop
color 2
print You got it in $tries tries!
color
