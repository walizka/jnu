# desc: the weather right now (needs Wi-Fi). try: weather Krakow
set city $args
if $city == then set city Warsaw
http w https://wttr.in/$city?format=%l:+%C+%t+(feels+%f),+wind+%w
if $error != then print weather: $error
if $error != then end
color 6
print $w
color
