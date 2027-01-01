# Network basics

## Router, switch, access point, extender, mesh

| Device | Job |
|---|---|
| Router | Joins your network to the internet; usually does NAT and DHCP |
| Switch | Connects wired devices inside one network |
| Access point | Adds Wi-Fi, fed by a cable |
| Extender | Repeats an existing Wi-Fi signal; easy, but can cost speed |
| Mesh | Several units working as one Wi-Fi network, linked by radio or cable |

## Double NAT
Two routers in a row, each translating addresses, for example a provider's router with your own router behind it.

```mermaid
flowchart LR
    I((Internet)) --> P[Provider router<br/>NAT 1] --> O[My router<br/>NAT 2] --> D[Devices]
```

**Signs:** port forwarding does not work, some games or calls have trouble, and your router's internet address is private (`10.x`, `172.16-31.x`, `192.168.x`). An address in `100.64.x` to `100.127.x` points to the provider's own shared NAT (CGNAT).

**Fix:** put the provider's device in bridge mode, or run your router as an access point only.

## VLAN
A way to split one physical switch or network into separate logical networks, for example cameras, guests and work computers. Traffic between them goes through a router or firewall, which decides what is allowed.

```mermaid
flowchart TB
    R[Router / firewall] --- S[Managed switch]
    S --- A[VLAN 10: computers]
    S --- B[VLAN 20: cameras]
    S --- C[VLAN 30: guests]
```

## Network cables

| Cable | Typical speed, up to 100 m |
|---|---|
| Cat5 | 100 Mb/s |
| Cat5e | 1 Gb/s |
| Cat6 | 1 Gb/s (10 Gb/s over shorter runs, about 55 m) |
| Cat6a | 10 Gb/s |

A gigabit port showing 100 Mb/s often means a damaged cable or a bad connector.
