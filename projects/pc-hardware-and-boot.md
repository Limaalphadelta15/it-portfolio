# PC hardware, drives and boot setup

## Hardware work (Lenovo ThinkPad P15v)
- Added more RAM and a second NVMe drive
- Opened it, cleaned out dust and replaced the CPU thermal paste, using an iFixit electronics toolkit

## How my drives are divided

```mermaid
flowchart TB
    subgraph D1[NVMe drive 1, 512 GB]
        A1[EFI partition, 2 GB]
        A2[Encrypted Linux, LUKS + btrfs]
    end
    subgraph D2[NVMe drive 2, 512 GB]
        B1[EFI and boot partitions]
        B2[Windows, NTFS, about 224 GB]
        B3[Linux, btrfs, about 246 GB]
    end
```

## How the computer starts

```mermaid
flowchart LR
    F[UEFI firmware] --> R[rEFInd menu]
    R --> L[Limine] --> X[Linux]
    R --> W[Windows Boot Manager]
```

I check and change the boot order with `efibootmgr`, and use the firmware boot menu and setup screens when something does not start.

## Rescue USB
I created a [MediCat USB](https://medicatusb.com), a computer repair toolkit built on [Ventoy](https://www.ventoy.net). One stick boots several tools and ISO images.

```mermaid
flowchart LR
    U[USB stick] --> V[Ventoy boot menu]
    V --> I[Linux and Windows installers]
    V --> P[Partition and recovery tools]
    V --> D[Diagnostics]
```

MediCat is for personal use: its authors warn that some bundled tools may not be properly licensed. At work I would use only official or open-source tools such as Ventoy, GParted, SystemRescue and MemTest86+.
