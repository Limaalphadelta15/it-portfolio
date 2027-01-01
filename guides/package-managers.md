# Package managers I use

| Task | Arch (pacman) | Debian, Mint (apt) | Red Hat, Rocky (dnf) | Windows (winget) |
|---|---|---|---|---|
| Update | `sudo pacman -Syu` | `sudo apt update && sudo apt upgrade` | `sudo dnf upgrade` | `winget upgrade --all` |
| Search | `pacman -Ss name` | `apt search name` | `dnf search name` | `winget search name` |
| Install | `sudo pacman -S name` | `sudo apt install name` | `sudo dnf install name` | `winget install name` |
| Remove | `sudo pacman -Rns name` | `sudo apt remove name` | `sudo dnf remove name` | `winget uninstall name` |

On Arch I also use `yay` for community (AUR) packages, and `flatpak` for sandboxed desktop apps.

I learnt these by using them on my own machines. I have been learning NixOS, where packages are declared in configuration files.
