# Linux login and lock screen

**Goal:** give the login and lock screens on my CachyOS computer one clean, matching design without risking being locked out.

**Status:** the login screen is installed on my own computer.

![Lock screen design](../images/lock-screen.png)

*Preview of the lock screen design, tested in a window.*

## My part

AI coding agents wrote most of the code. I wrote the requirements, set the safety rules, reviewed the result and decided what to install.

## Safety rules I set

- Build and test in a separate folder, never on the live system.
- Use a fake password check in previews.
- If the new login screen fails to start, the original one must start instead.
- Keep the existing password and fingerprint checks.
- Include an uninstall script that restores the original files.

## How it is put together

`greetd` runs a launcher script. If my screen is missing, fails to load or does not appear in 30 seconds, the original one starts instead.

- [Example configuration and fallback launcher](../configs/login-fallback.md)

The project also has install and uninstall scripts with checks and backups. The example is simplified, and the real code was written with AI coding agents.

## How the fallback works

```mermaid
flowchart TD
    A[greetd starts the launcher] --> B{My screen present<br/>and loads?}
    B -->|yes| C{Appears within<br/>30 seconds?}
    C -->|yes| D[My login screen]
    B -->|no| E[Original login screen]
    C -->|no| E
```

## Why it matters

A login screen is small, but a mistake can lock the user out. The fallback and the way back mattered more than the design.

CachyOS and its logo belong to the CachyOS project. The lock screen is based on Omarchy.
