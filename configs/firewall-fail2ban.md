# Example: firewall and fail2ban

## ufw

```bash
sudo ufw default deny incoming
sudo ufw default allow outgoing
sudo ufw allow from 198.51.100.7 to any port 2222 proto tcp   # example admin address
sudo ufw enable
sudo ufw status verbose
```
Allow your current way in before enabling the firewall.

## fail2ban

Install `fail2ban` and `nftables`. File: `/etc/fail2ban/jail.d/sshd.local`

```ini
[sshd]
enabled  = true
port     = 2222        ; must match the real SSH port
backend  = systemd
maxretry = 4           ; failures before a ban
findtime = 10m         ; counted within this window
bantime  = 1h
```

File: `/etc/apt/apt.conf.d/20auto-upgrades` for automatic updates

```text
APT::Periodic::Update-Package-Lists "1";
APT::Periodic::Unattended-Upgrade "1";
```

## Prove it works

```bash
sudo fail2ban-client -t
sudo fail2ban-client set sshd banip 203.0.113.99
sudo nft list table inet f2b-table      # the address and port should appear
sudo fail2ban-client set sshd unbanip 203.0.113.99
```
A running service does not prove that anything gets blocked.
