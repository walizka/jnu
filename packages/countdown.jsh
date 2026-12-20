# desc: countdown timer. try: countdown 10
set from $args
if $from == then set from 10
let n = $from
loop:
print $n...
sleep 1000
let n = n - 1
if $n > 0 goto loop
color 3
print BOOM! Time is up.
color
