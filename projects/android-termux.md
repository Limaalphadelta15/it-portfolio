# Android: open-source apps and Claude Code in Termux

## Open-source app sources

| Source | What it is |
|---|---|
| [F-Droid](https://f-droid.org) | A catalogue of free and open-source Android apps |
| [Obtainium](https://github.com/ImranR98/Obtainium) | Installs and updates apps straight from their release pages |
| GitHub Releases | APK files published by the developer |

Installing from outside the Play Store means allowing "unknown apps". Only do it for sources you trust, and check the developer's name and address.

## Claude Code on a phone
I installed Claude Code on Android using Termux. Android isn't officially supported. One way that works is a Linux distribution inside Termux with `proot-distro` (no root needed; 4 GB of RAM or more recommended):

```bash
pkg update && pkg upgrade
pkg install proot-distro
proot-distro install ubuntu
proot-distro login ubuntu
# inside Ubuntu
apt update && apt install -y curl git
curl -fsSL https://claude.ai/install.sh | bash
export PATH="$HOME/.local/bin:$PATH"   # if "claude" is not found
```

Termux itself should come from F-Droid or its GitHub releases. The installer is a script from the internet, so use only the official address.
