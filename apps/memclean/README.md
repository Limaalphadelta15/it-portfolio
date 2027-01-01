# Memclean

*Built with AI coding agents (Claude Code), which wrote most of the code. My part was deciding what it should do and trying it on my own laptop.*

See what every app on your Omarchy desktop costs in memory, CPU, and battery,
and deal with the expensive ones: close them, freeze them, or squeeze their
idle memory into compressed swap. Autopilot can watch for you.

Memclean treats each app the way systemd and Hyprland launch it, as one
cgroup under your user's `app.slice`. The kernel already counts memory and
CPU per cgroup, and you own those cgroups, so Memclean needs no root to:

- **Close** an app the normal way (Hyprland closes its windows, so it can ask
  about unsaved work), or **force-close** the whole app at once.
- **Freeze** an app: it keeps its memory and windows but uses no CPU at all.
  Switching to it in Hyprland wakes it instantly.
- **Trim** an app: the kernel moves its coldest memory into compressed zram
  swap, freeing RAM without closing anything.

## What it shows

- Memory, CPU, power draw, battery time left, swap, and memory pressure (PSI),
  each with the last three minutes as a sparkline.
- Every app with its memory, CPU, an estimate of its share of the battery
  drain on battery, and an **impact** score that ranks what costs the most.
- One line of advice: what to close or freeze right now, and how many minutes
  of battery it would buy.

## Autopilot

Press `A` to cycle **Off**, **Advise**, and **Act**.

| Situation | Advise | Act |
| --- | --- | --- |
| An app you haven't used for 3 minutes burns 30%+ of a core for 2 minutes | Notification with Freeze and Close buttons | Freezes it (it wakes when you switch to it) |
| Memory pressure stalls apps, or under 8% is left | Notification naming the biggest idle app | Trims all idle apps |
| You unplug in Performance mode | Notification | Switches to Balanced |
| Battery at 25% or less | | Switches to Power Saver |
| Charger back | | Restores your power profile |

Autopilot never closes an app by itself. Terminals (they hold your shells and
agents), 1Password, Superwhisper, and background services are protected by
default; press `P` to protect or unprotect any app.

## Shortcuts

| Key | Action |
| --- | --- |
| `Space` | Optimise: trim idle apps, and leave Performance mode on battery |
| `↑` `↓` / `J` `K` | Select an app |
| `C` / `Delete` | Close the app |
| `Shift+C` | Force-close the app |
| `F` | Freeze or thaw |
| `T` | Trim its idle memory |
| `P` | Protect or unprotect |
| `H` | Close the biggest energy hogs (asks first) |
| `A` | Autopilot: Off, Advise, Act |
| `S` | Sort by impact or memory |
| `?` | Show every shortcut |
| `Q` | Quit |

## Command line

```sh
memclean               # open the window
memclean status        # what each app costs right now
memclean status --json # the same, for scripts and agents
```

## Build

```sh
bin/build    # build/memclean
bin/test     # unit tests, offscreen
bin/install  # makepkg -fsi, adds Memclean to the app launcher
```

Settings live in `~/.config/memclean/settings.ini`. The window follows the
Omarchy theme and language (English, Russian, Romanian) live.
