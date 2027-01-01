# Network troubleshooting order

For a Linux computer that uses NetworkManager and systemd-resolved. Work from the inside out and stop at the first step that fails.

| Step | Command | If it fails |
|---|---|---|
| 1. Is the link up? | `ip -br link` | Check the cable, port or Wi-Fi |
| 2. Is there an address and a gateway? | `ip -br -4 addr` and `ip route` | Reconnect to renew the DHCP lease |
| 3. Can I reach the router? | `ping -c 4 ROUTER-IP` | The problem is local |
| 4. Can I reach the internet? | `ping -c 4 1.1.1.1` | Check the router or provider |
| 5. Do names work? | `resolvectl query example.com` | See [DNS problems](dns.md) |
| 6. Does the website answer? | `curl -Iv https://example.com` | Check the site, VPN, proxy or firewall |

Some networks block ping, so one failed ping isn't proof on its own.

## As a flowchart

```mermaid
flowchart TD
    A{Link up?} -->|no| A1[Cable, port or Wi-Fi]
    A -->|yes| B{Address and gateway?}
    B -->|no| B1[Renew DHCP lease]
    B -->|yes| C{Router answers?}
    C -->|no| C1[Local problem]
    C -->|yes| D{Internet by IP?}
    D -->|no| D1[Router or provider]
    D -->|yes| E{Names resolve?}
    E -->|no| E1[DNS]
    E -->|yes| F[Check site, VPN, proxy, firewall]
```

## Useful commands

```bash
# Renew the address. Only at the computer itself: over SSH this can cut you off.
nmcli connection show --active
nmcli connection down "NAME" && nmcli connection up "NAME"

# Cable speed: 100Mb/s on a gigabit port often means a bad cable
sudo ethtool INTERFACE

# Where packets are lost
mtr -rw -c 10 1.1.1.1

# Which programs are listening
sudo ss -tulpn

# Recent network messages
journalctl -u NetworkManager -n 50 --no-pager
```

In `mtr`, loss at one hop that doesn't continue to the end is usually harmless.
