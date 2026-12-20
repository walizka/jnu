# desc: a cow says something. try: moo hello
set t $args
if $t == then input t What should the cow say?
len n $t
let n = n + 2
set bar
let i = 0
grow:
set bar $bar-
let i = i + 1
if $i < $n goto grow
print  $bar
print < $t >
print  $bar
print         \   ^__^
print          \  (oo)\_______
print             (__)\       )\/\
print                 ||----w |
print                 ||     ||
