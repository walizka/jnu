# desc: shows your public IP address (needs Wi-Fi)
http ip https://api.ipify.org
if $error != then print ip: $error
if $error != then end
print Your public IP: $ip
