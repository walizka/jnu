# desc: calculator. type things like (2+3)*4
print Calculator: + - * / % and ( ). Type q to quit.
loop:
input e >
if $e == q then end
if $e == then goto loop
let r = $e
color 2
print = $r
color
goto loop
