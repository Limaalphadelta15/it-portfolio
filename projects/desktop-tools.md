# QR scanner and fingerprint sign-in

I set these up on my Linux laptop with help from AI assistants, which wrote much of the script.

## QR scanner using the webcam
[webcam-qr](../scripts/webcam-qr) scans a code, copies it to the clipboard and offers to join Wi-Fi from a Wi-Fi QR code. It cycles the camera exposure so bright phone screens can still be read.

## Fingerprint for sudo
The laptop's Synaptics reader works with `fprintd`. Before editing PAM, keep a second root shell open so a mistake cannot lock you out. The line goes before the other `auth` lines in `/etc/pam.d/sudo`:

```
auth      sufficient pam_fprintd.so
```

`sufficient` means the password still works if the fingerprint fails.
