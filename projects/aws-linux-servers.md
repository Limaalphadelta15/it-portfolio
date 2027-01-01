# Linux servers on AWS

**Goal:** learn to create, secure and look after cloud servers.

**Status:** Debian 13 and Red Hat Enterprise Linux 10 servers built on EC2 (December 2026). The Debian server is hardened.

## Layers of protection

```mermaid
flowchart LR
    A[My computer] -->|SSH key| B[AWS security group<br/>my address only]
    B --> C[ufw firewall<br/>SSH port only]
    C --> D[sshd<br/>no root, no passwords]
    D --> E[Debian 13 server]
    F[fail2ban] -.bans repeated failures.-> C
```

## Debian hardening

| Setting | Value |
|---|---|
| Root login | Off |
| Password login | Off, SSH keys only |
| Login attempts | 3 |
| Time allowed to log in | 20 seconds |
| X11 and agent forwarding | Off |
| SSH port | Moved from 22, which is closed |
| Firewall (ufw) | Only the SSH port is open |
| AWS security group | SSH from my own address only |
| fail2ban | Set to ban repeated failed logins |

Moving the SSH port mainly reduces noise in the logs. The keys and the address limit do the real protection.

## How I did it, step by step

1. Launched a `t3.micro` EC2 instance with Debian 13, with a key pair attached.
2. Connected with the key, then updated:

   ```bash
   ssh -i key.pem admin@203.0.113.10
   sudo apt update && sudo apt upgrade
   ```

3. Allowed the new SSH port in the AWS security group and in ufw before closing port 22.

   ```bash
   sudo ufw allow 22/tcp      # keep the current way in until 2222 works
   sudo ufw allow 2222/tcp
   sudo ufw enable
   ```

4. Edited the SSH settings, checked them, and tested a second login before closing the first session:

   ```bash
   sudo nano /etc/ssh/sshd_config
   sudo sshd -t && sudo systemctl reload ssh
   ssh -i key.pem -p 2222 admin@203.0.113.10
   ```

5. Turned on fail2ban for SSH.
6. Once the login on 2222 worked, removed the port 22 rule (`sudo ufw delete allow 22/tcp`).
7. Installed Git, Node.js 20 and the AWS SSM agent.

*The commands in steps 3 to 5 are the standard ones for these settings, reconstructed from my notes. Port 2222 and the address are examples.*

## Configuration files

- [Example SSH settings](../configs/ssh-server.md)
- [Example firewall, fail2ban and updates](../configs/firewall-fail2ban.md)

## Mistakes and problems

- **Node.js 20 is past end of life.** It should be replaced with a supported version.

- **fail2ban looked fine but never blocked anyone.** A review in January 2027, done with AI help, showed two faults: the jail watched port 22 instead of 2222, and the `nft` tool it needs was not installed. We set the port, installed `nftables`, then manually banned an example address and checked the firewall rule appeared. This tested the blocking; I have not yet tested that real failed logins trigger it. Lesson: "the service is running" does not mean it works; test the result.

- **A setting I thought was off was still on.** In January 2027 I compared my notes with the running server using `sudo sshd -T`, with my AI assistant. X11 forwarding showed `yes`: an earlier line in the file won, because `sshd` uses the first value it reads. We commented it out, ran `sshd -t`, reloaded and tested a new login. Check what the server is actually doing, not what you think you wrote.

- **I couldn't log in to my first two servers.** I had created them without a key pair. I deleted them and attached a key to the third.
- **An upgrade can undo the hardening.** When `apt` asks about `sshd_config`, I keep the local version. Otherwise the port could go back to 22.
- **I didn't get a remote desktop working on Red Hat.** `xrdp` and `tigervnc-server` weren't in the RHEL 10 or EPEL 10 repositories when I tried. I use SSH instead.

The Red Hat server hasn't had the same hardening yet.

## Useful checks

```bash
sudo sshd -t                        # is the SSH config valid?
sudo ufw status                     # which ports are open?
sudo fail2ban-client status sshd    # is the SSH jail active?
```

After changing SSH settings, keep the current session open and test a second login before closing it. A mistake can lock you out.
