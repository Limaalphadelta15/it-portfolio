# Example: small office phone system (FreePBX)

## Virtual machine

| Item | Example |
|---|---|
| System | FreePBX on a Debian virtual machine |
| Memory and disk | 4 GB, 40 GB |
| Network | Bridged, fixed address such as `192.168.1.50` |

## Extensions and call routing

| Number | Purpose | No answer |
|---|---|---|
| 201-204 | Staff phones (PJSIP), a long random secret each | Voicemail |
| 700 | Everyone, ring all for 30 seconds | Voicemail |
| 701-703 | One group per department | Go to 700 |

Menu: press 1, 2 or 3; after 5 seconds or an invalid key, ring everyone. Direct dialling off.

## Security settings
- Firewall on, trusting only the local network
- Anonymous and guest SIP calls off
- SSH with keys, fail2ban on
- Nothing forwarded from the router

## Calls with no sound
Settings > Asterisk SIP Settings > NAT > Local Networks: add your network, such as `192.168.1.0/24`, then:

```bash
fwconsole restart
asterisk -rx "pjsip show endpoints"    # which phones are registered
asterisk -rvvv                          # watch a call live
```
Dial `*43` for an echo test.
