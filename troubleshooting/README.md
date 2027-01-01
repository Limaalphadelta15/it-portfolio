# How I troubleshoot

These checklists were put together with AI help. The linked cases are from my own devices.

```mermaid
flowchart LR
    A[Ask what happened<br/>and what changed] --> B[Reproduce it]
    B --> C[Read errors and logs]
    C --> D[Change one thing]
    D --> E{Fixed?}
    E -->|no| C
    E -->|yes| F[Test again and write it down]
```

| Platform | Checklist | Real case |
|---|---|---|
| Network | [Network](#network) | [Wi-Fi driver crashes](laptop-fixes.md), [calls with no sound](../projects/phone-system-lab.md) |
| Windows | [Windows](#windows) | [Setup notes](../projects/windows-setup.md) |
| Linux | [Linux](#linux) | [Overheating](../projects/laptop-thermals.md), [boot repair](boot-repair.md) |
| Android and iPhone | [Phones](#android-and-iphone) | [Camera crash](galaxy-a16-camera-reset.md), [old tablet](../projects/old-tablet-reuse.md) |

## Network

First question: one device or all of them? One device points to that device; all of them points to the router or provider.

| Symptom | Check | Likely fix |
|---|---|---|
| No connection | Wi-Fi on, cable, airplane mode | Reconnect, forget and rejoin |
| Address starts `169.254` | No answer from DHCP | Renew the address, restart the router |
| Internet by IP works, names fail | DNS | Change or flush DNS |
| Slow or drops in one room | Signal and band | Move the access point, choose 2.4 or 5 GHz |

Step by step: [network troubleshooting order](../guides/network-troubleshooting.md)

## Windows

| Symptom | Check | Command or place |
|---|---|---|
| No network | Address and gateway | `ipconfig /all`, `ping`, `ipconfig /release` then `/renew` |
| Names fail | DNS | `nslookup example.com`, `ipconfig /flushdns` |
| Slow | What is using resources | Task Manager, startup apps, free disk space |
| Crashes or odd errors | Logs | Event Viewer, Reliability Monitor |
| Damaged system files | Integrity | As administrator: `DISM /Online /Cleanup-Image /RestoreHealth`, then `sfc /scannow` |
| Device not working | Driver | Device Manager: update or roll back |

## Linux

| Symptom | Command |
|---|---|
| What went wrong since boot | `journalctl -p err -b` |
| A service is failing | `systemctl status NAME`, `journalctl -u NAME` |
| Hardware or driver | `sudo dmesg`, `lspci -k`, `lsusb` |
| Disk full | `df -h`, `du -sh *` |
| Slow or hot | `top`, `free -h`, `sensors` |
| Broke after an update | Check the package log, roll back a snapshot or downgrade |

## Android and iPhone

| Symptom | Check |
|---|---|
| No Wi-Fi or mobile data | Airplane mode, forget the network, reset network settings (this erases saved Wi-Fi) |
| App crashes | Update it, clear its cache (Android) or reinstall after checking data is saved |
| Battery drains | Battery usage by app |
| Notifications or calls missing | Battery restrictions (Android), background refresh and permissions |
| Restarts or freezes | When it started, what changed, storage space, safe mode (Android) |
| Deeper Android faults | `adb bugreport`, `adb logcat` |

Back up before any reset, and verify who owns the device and account first.
