# Business phone system lab (FreePBX)

**Goal:** test whether a small UK property business could use one phone number with a menu, and have calls ring on several staff phones.

**Status:** internal calls and the "everyone" ring group work in my lab, and the menu sends calls to the right place. One phone still loses its connection, so not every menu option rings reliably. The outside phone line, voicemail and remote staff phones have not been set up.

I used AI assistants for research and step-by-step help, and did the setup and phone tests myself.

## What I built

- FreePBX 17 (Asterisk 22) in a Debian 12 virtual machine on my Linux computer
- Two network cards: one for administration, one for the phones
- Four extensions, three of them tested: an Android phone, an iPhone and a desktop softphone
- A recorded menu: press 1, 2 or 3 for a department, or wait to reach everyone
- Ring groups that pass unanswered calls to the "everyone" group

```mermaid
flowchart LR
    Caller --> Menu
    Menu -->|1| TeamA[Team A]
    Menu -->|2| TeamB[Team B]
    Menu -->|3| TeamC[Team C]
    Menu -->|no key| Everyone
    TeamA -->|no answer| Everyone
    TeamB -->|no answer| Everyone
    TeamC -->|no answer| Everyone
```

## How the lab is connected

```mermaid
flowchart LR
    subgraph PC[My Linux computer]
        VM[FreePBX 17 virtual machine<br/>Debian 12]
    end
    PC -->|NAT network: administration| VM
    VM ---|bridged network card: phones| LAN((Local network))
    LAN --- A[Android phone]
    LAN --- I[iPhone]
    LAN --- D[Desktop softphone]
```

## Problems and causes

| Problem | Cause | Result |
|---|---|---|
| Calls connected without sound | The server gave local phones its public address | Added the local network to the SIP NAT settings and restarted. Sound worked. |
| Pressing 1 hung up | The Android phone kept losing its registration, so nobody was available | Found in the Asterisk log. The routing was correct. |
| The iPhone didn't answer reliably | The app went into the background and disconnected | Needs push notifications, which need an outside service. Still a limit. |

## Settings

[Example settings and commands](../configs/phone-system.md)

## Security

- No ports are forwarded from the router to the lab
- Anonymous and guest calls are off
- SSH uses keys, and fail2ban is active

A later check found more to fix before real use: administration pages open to the whole local network, unused modules enabled, automatic security updates off, and calls not encrypted.

## What I learned

- Check the logs before changing the configuration.
- Test on real phones. Android and iPhone behave differently in the background.
- A system that works in a lab still needs a security check and acceptance tests.
