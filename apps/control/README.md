# Control

*Built with AI coding agents (Claude Code), which wrote most of the code. My part was deciding what it should do and trying it on my own laptop.*

![Control Screenshot](screenshot.png)

A Windows 11-style device settings and system control center for Omarchy Linux. Tweak display resolution and fractional scaling, night light temperature, PipeWire audio, power and idle timers, themes, fonts, wallpapers, Hyprland window gaps/rounding/opacity/animations, mouse sensitivity and acceleration, touchpad natural scroll, XKB keyboard layouts and repeat rates, Wi-Fi and Bluetooth, Quickshell bar and startup apps, custom keybindings, system language, and running processes from one unified GUI or CLI.

## Keyboard Shortcuts

| Shortcut | Action |
|----------|--------|
| `?` | Show or hide the keyboard shortcuts overlay |
| `/` | Focus the instant settings search bar |
| `Space` | Refresh live system telemetry and device settings |
| `1` – `8` | Jump directly to a settings category (`System`, `Personalization`, `Devices`, `Network`, `Shell`, `Keybindings`, `Language`, `Task Manager`) |
| `Ctrl+Z` | Undo last configuration change |
| `Ctrl+Shift+Z` | Redo configuration change |
| `Q` | Quit Control |

## Headless CLI

```sh
control status --json
control set theme "Catppuccin" --json
control set corners rounded --json
control set opacity glassy --json
control skill install
```

## Build, Test & Install

```sh
./bin/build
./bin/test
./bin/install
```
