# Example: Linux network tuning

File: `/etc/sysctl.d/99-network-example.conf`

```text
net.core.rmem_max = 16777216               # larger receive buffer
net.core.wmem_max = 16777216               # larger send buffer
net.ipv4.tcp_congestion_control = bbr      # often better on lossy links
net.core.default_qdisc = fq                # queueing used with BBR
net.ipv4.tcp_mtu_probing = 1               # recover from MTU problems
```

```bash
sudo sysctl --system                  # apply
sudo iw reg set XX                    # replace XX with your country code
ethtool -g INTERFACE                  # supported wired ring sizes
sudo rm /etc/sysctl.d/99-network-example.conf && sudo reboot      # undo
```
Measure speed before and after. If nothing improves, remove the change.
