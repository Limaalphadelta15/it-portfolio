# Reusing an old Galaxy Tab 2

I worked on this with an AI assistant (Claude Code), which did much of the analysis and scripting.

**Goal:** turn a 2012 tablet with 1 GB of RAM (Android 4.4, CyanogenMod) into a dedicated home camera viewer.

- Secure websites failed because the certificate list was out of date, so the missing root certificates were added.
- The camera's service needed newer TLS than the tablet offered by default, so the system's TLS library was patched, keeping the originals for restore.
- Unused apps were disabled and memory and storage settings tuned.

Android 4.4 no longer gets security updates, so the tablet should do this one job only.

The work came with an undo script that restores the apps and main settings.

