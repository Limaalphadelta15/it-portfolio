# Example: SSH server hardening

File: `/etc/ssh/sshd_config.d/00-hardening.conf`. `sshd` uses the **first** value it reads for a setting, so a file that loads early wins.

```text
Port 2222                       # example port; cuts log noise, not a security control by itself
PermitRootLogin no              # log in as a normal user, then use sudo
PasswordAuthentication no       # keys only
KbdInteractiveAuthentication no
PubkeyAuthentication yes
AllowUsers exampleadmin         # only this account may log in
MaxAuthTries 3                  # attempts per connection
LoginGraceTime 20               # seconds to finish logging in
X11Forwarding no                # not needed on a server
AllowAgentForwarding no
ClientAliveInterval 300         # drop dead sessions
ClientAliveCountMax 2
```

## Apply without locking yourself out

```bash
sudo sshd -t                    # check syntax
sudo systemctl reload ssh
sudo sshd -T | grep -E 'port|passwordauthentication|x11forwarding'   # what is really in use
ssh -p 2222 exampleadmin@203.0.113.10     # test a second login before closing the first
```
