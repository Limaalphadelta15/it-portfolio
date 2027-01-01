# Docker Desktop on Arch — Fixing Install Conflict and Sign-in

*A fix from my own computer (Omarchy / CachyOS, December 2026). The write-up was made with AI help.*

## The Short Version

| Problem | Cause | Fix |
| --- | --- | --- |
| Docker Desktop would not install | Two installed packages already owned files it wanted to add | Remove those two packages, then install |
| `docker login` failed at the last step | `pass`, the password store, was never set up | Create a GPG key, then run `pass init` |
| The Google button did nothing | Most likely the same `pass` problem (not proven) | Set up `pass`, then restart Docker Desktop |

## Words Used Here

- **pacman**: the program that installs software on Arch-based systems.
- **Package**: a piece of software, plus a list of the files it owns.
- **pass**: a password store. It keeps each secret in an encrypted file.
- **GPG key**: the key `pass` uses to lock and unlock those files.
- **Passphrase**: the password that protects the GPG key.

---

## Problem 1: Docker Desktop Would Not Install

### What we saw
```
error: failed to commit transaction (conflicting files)
docker-desktop: /usr/lib/docker/cli-plugins/docker-buildx exists in filesystem (owned by docker-buildx)
docker-desktop: /usr/lib/docker/cli-plugins/docker-compose exists in filesystem (owned by docker-compose)
Errors occurred, no packages were upgraded
```

### What it means
Two packages cannot own the same file. `docker-buildx` and `docker-compose` were already installed, and Docker Desktop brings its own copies of both. Pacman stopped before changing anything.

### How to fix it
1. Check that nothing needs the old packages. Look for `Required By : None`:
   ```bash
   pacman -Qi docker-buildx docker-compose | grep -E '^(Name|Required By)'
   ```
2. Remove them. Keep the `docker` package, because it provides the `docker` command:
   ```bash
   sudo pacman -R docker-buildx docker-compose
   ```
3. Install Docker Desktop from the downloaded file:
   ```bash
   sudo pacman -U ~/Downloads/docker-desktop-x86_64.pkg.tar.zst
   ```

### For any "conflicting files" error
1. Read the end of the error line. It names the package that owns the file.
2. If a package owns it, check whether anything needs that package. If not, and the new package replaces it, remove the old one.
3. If no package is named, run `pacman -Qo /path/to/file` to check for an owner. If there is none, find out where the file came from before moving it.
4. Do not reach for `--overwrite` first. It can leave two packages claiming the same file, which can break later updates.

---

## Problem 2: Sign-in Did Not Work

### What we saw
The Google button in Docker Desktop did nothing. Its log said:
```
Blocking opening of external window with URL: app://dd/dashboard/login?utm_source=login_page#
```
Then `docker login` in the terminal gave the clearer error:
```
error storing credentials - err: exit status 1, out: `pass not initialized: exit status 1: Error: password store is empty. Try "pass init".`
```

### What it means
- Docker needs a safe place to save your login. On Linux, Docker Desktop uses `pass`.
- `pass` was installed but not set up, and there was no GPG key for it to use.
- With `docker login`, the browser part worked, but Docker had nowhere to save the result.
- The Google button had no real web address behind it, so no browser opened. The browser settings were fine.

> The terminal error proves `pass` was the problem for `docker login`. That it also broke the Google button is a likely explanation, not a proven one.

### How to fix it
1. Create a GPG key. Enter your name and email, type `O`, then choose a passphrase:
   ```bash
   gpg --generate-key
   ```
2. Check that the key exists. You should see a block starting with `sec`:
   ```bash
   gpg --list-secret-keys
   ```
3. Copy the long string from that block and give it to `pass`:
   ```bash
   pass init PASTE_KEY_HERE
   ```
   It should say `Password store initialized for ...`.
4. Sign in and look for `Login Succeeded`:
   ```bash
   docker login
   ```
5. Restart Docker Desktop. This stops any containers running in it:
   ```bash
   systemctl --user restart docker-desktop
   ```

### State when this note was written
- The GPG key exists, `pass` is set up, and Docker has saved entries in it.
- Docker Desktop had not been restarted yet, so the Google button had not been retested.

---

## Quick Checks for Next Time

```bash
# Which Docker packages are installed?
pacman -Q | grep -i docker

# Is Docker Desktop running?
systemctl --user is-active docker-desktop

# Is there a GPG key?
gpg --list-secret-keys

# Is pass set up? This should print a key ID.
cat ~/.password-store/.gpg-id

# Which Docker is the terminal using? The one with * is active.
docker context ls

# What did Docker Desktop's window complain about?
grep -i error ~/.docker/desktop/log/host/electron-*.log | tail -20
```

## How to Work Through Problems Like This

1. **Read the whole error.** Both errors named the cause, and the second one even suggested the fix.
2. **If a button does nothing, try the same thing in the terminal.** `docker login` gave a clear message when the button gave none.
3. **Check the logs** if there is still no message.
4. **Change one thing, then test again**, so you know what fixed it.
5. **Check that each step worked** before starting the next one.

## Things to Remember

- **Keep the passphrase safe.** Without it, `pass` cannot unlock what it saved. For Docker, you would need a new key and a new sign-in.
- **Never share** the passphrase or the `~/.gnupg` folder.
- **Docker Desktop does not update with `pacman -Syu`.** Download the new version and install it with `sudo pacman -U`.
- **Docker Desktop and the normal Docker Engine keep separate containers and images.** If some seem to be missing, switch between them:
  ```bash
  docker context use desktop-linux   # Docker Desktop
  docker context use default         # normal Docker Engine
  ```
