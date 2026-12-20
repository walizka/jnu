# desc: rock, paper, scissors against JNU
let you = 0
let me = 0
print Rock, paper, scissors! Type r, p or s. (q quits)
loop:
input p You:
if $p == q goto done
if $p != r then if $p != p then if $p != s goto loop
rand c 1 3
if $c == 1 then set ai r
if $c == 2 then set ai p
if $c == 3 then set ai s
print JNU: $ai
if $p == $ai then print Draw.
if $p$ai == rs then let you = you + 1
if $p$ai == pr then let you = you + 1
if $p$ai == sp then let you = you + 1
if $p$ai == sr then let me = me + 1
if $p$ai == rp then let me = me + 1
if $p$ai == ps then let me = me + 1
print Score: you $you, JNU $me
goto loop
done:
print Final score: you $you, JNU $me
