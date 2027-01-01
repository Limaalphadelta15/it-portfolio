# Setting up and maintaining Windows

## Clean-up and settings
I used Chris Titus Tech's [WinUtil](https://github.com/ChrisTitusTech/winutil) to remove clutter and adjust Windows. It runs a script from the internet in an administrator window, so only use the official address and read what each option does first.

## Software with winget

| Task | Command |
|---|---|
| See what is installed | `winget list` |
| Install | `winget install <name>` |
| Update everything | `winget upgrade --all` |
| Remove | `winget uninstall <name>` |

## Repairing Windows

| Problem area | Command |
|---|---|
| Windows image (run first) | `DISM /Online /Cleanup-Image /RestoreHealth` |
| System files | `sfc /scannow` |
| Disk errors | `chkdsk C: /f /r` |

Run these in an administrator window. `chkdsk /f /r` on C: needs a restart and can take hours, so back up first.

## Performance tuning
I applied gaming optimisations (capture, graphics, power and network settings) and kept a script that reverses them. Some of them turn off Memory Integrity, which trades security for speed. I would not do that on a work computer. The tuning was done with AI help.
