# Understanding and improving my home network

## What I did
- Mapped the devices on my own network with Nmap and Zenmap
- Identified the router, extenders and access points, and learnt the difference between them
- Checked the equipment for weak settings and updated firmware
- Connected cameras and other devices, choosing between 2.4 GHz and 5 GHz
- Adjusted the setup to get better speed and coverage

## How the pieces fit

```mermaid
flowchart TB
    I((Internet)) --> R[Router<br/>routes, gives addresses by DHCP, Wi-Fi]
    R -->|cable| AP[Access point<br/>adds Wi-Fi from a wired link]
    R -.Wi-Fi.-> E[Extender<br/>repeats the Wi-Fi signal]
    R --> PC[Computers]
    AP --> Ph[Phones]
    E --> C[Cameras]
```

## 2.4 GHz or 5 GHz

| | 2.4 GHz | 5 GHz |
|---|---|---|
| Range and walls | Reaches further | Shorter range |
| Speed | Lower | Higher |
| Crowding | Often busy | Usually less busy |
| Typical use | Cameras and smart devices, many of which support only this | Laptops, phones, streaming |

A repeating extender can cost speed, so a cabled access point is better where a cable is possible.

## Commands

```bash
ip -br -4 addr                 # my address
ip route                       # the router (gateway)
nmap -sn 192.168.1.0/24        # which devices are on the network
nmap -sV 192.168.1.1           # which services the router offers
ping -c 4 192.168.1.1          # can I reach it?
mtr -rw -c 10 1.1.1.1          # where are packets lost?
```

Addresses are examples. Only scan networks you own or have permission to test.
