# Galaxy A16 restarting when the front camera opens

I worked on this with an AI assistant (Claude Code), which did much of the analysis and scripting.

**Symptom:** the phone went black and rebooted when the front camera started, mostly during face or selfie checks such as banking identity checks. It began after a firmware update on 28 October 2026.

**Evidence collected**
- A full `adb bugreport`, the last kernel log before a reset, and the phone's reset history
- Five watchdog resets with the same kernel signature
- The kernel log showed the front sensor stream stopping and restarting at once, then a memory fault in the camera image processor

**Conclusion:** most likely a camera driver bug in that firmware (the camera hardware writing to memory that had already been released). This is an interpretation of the logs; a hardware fault is not ruled out.

**Also found:** the Bluetooth system service had crashed 22 times since April, with a matching signature in the recent crash records.

**Output:** a bug report for the manufacturer with steps to reproduce, evidence and a clear request.
