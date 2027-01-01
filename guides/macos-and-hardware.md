# macOS, processors, drives and packages

## macOS
On my IT placement I checked a MacBook before a new starter received it: specification, battery health, FileVault encryption, firewall, updates and installed apps, then wrote a checklist.

| Check | Where |
|---|---|
| Model, chip, memory | Apple menu > About This Mac |
| Battery health | System Settings > Battery |
| Disk encryption | System Settings > Privacy & Security > FileVault |
| Firewall | System Settings > Network > Firewall |
| Updates | System Settings > General > Software Update |
| Disk problems | Disk Utility > First Aid |

## Processors: Intel/AMD and ARM

| | x86-64 (Intel, AMD) | ARM (Apple silicon, most phones) |
|---|---|---|
| Strength | Widest software and hardware support | Less power and heat for the work done |
| Software | Most desktop PC software is built for it | Needs ARM builds; Macs run many Intel apps through Rosetta 2, which Apple is phasing out after macOS 27 |

Before installing anything, check the architecture: `uname -m` on Linux or macOS shows `x86_64`, `arm64` or `aarch64`.

On Apple silicon Macs memory and storage can't normally be upgraded later, so choose enough when buying.

## NVMe, SATA SSD, hard disk

| Drive | Connection | Rough speed |
|---|---|---|
| Hard disk | SATA, spinning | 100 to 250 MB/s |
| SATA SSD | SATA | about 550 MB/s |
| NVMe SSD | PCIe, usually an M.2 slot | 2,000 to 7,000 MB/s and more |

M.2 is the shape of the slot; NVMe is how the drive talks. Some M.2 drives are SATA, so check before buying.

## Packages
A package is a program bundled with information about its version and what else it needs. A package manager installs, updates and removes packages from trusted sources.

- Linux: [pacman, apt, dnf](package-managers.md)
- Windows: `winget`
- macOS: the App Store, or [Homebrew](https://brew.sh) (`brew install name`)
