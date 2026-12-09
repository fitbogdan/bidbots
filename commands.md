# Quick commands to log into the server:

sudo openvpn --config <vpn file>
username: bogdan-mihai.acalfoaie
password: You know...

Then:

nslookup s-endure-1.info.local 10.100.0.1
(Its 10.100.0.30)


Then:

ssh bogdan-mihai.acalfoaie@10.100.0.30

Then run executable with or without custom port


# Wireshark:

In wireshark if on VPN go on tun0,

Filter by:
tcp.port == <port used, default is 1069>

right click a packet, follow, tcp stream
