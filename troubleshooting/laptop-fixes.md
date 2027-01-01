# Fixes on my ThinkPad P15v (Linux)

I worked on this with an AI assistant (Claude Code), which did much of the analysis and scripting.

## Wi-Fi driver crashing at login
- **Symptom:** 15 `iwlwifi` "Microcode SW error" crashes over 3 boots, all when joining one access point using mixed WPA2/WPA3.
- **Change:** set that connection to `pmf 1`, so it joins with WPA2.
- **Trade-off:** this gives up WPA3 and protected management frames on that connection. It is a workaround, not a security improvement.

  ```bash
  nmcli connection modify "HOME_WIFI" 802-11-wireless-security.pmf 1
  journalctl -k --since today | grep "Microcode SW error"
  ```
- **Result:** no crash on the first login afterwards. WPA3 as the trigger is my best explanation, not proven.

## CPU hitting 100°C
*An earlier job on a previous Linux install. The [later thermal work](../projects/laptop-thermals.md) was on a newer install with tighter limits, so its numbers differ.*

- **Checked:** I replaced the thermal paste first. Idle temperature and cooling were good, but the cooler could only handle about 55 W while the power limit was 83 W.
- **Change:** capped the long-term limit to 45 W and shortened the burst window from 28 to 8 seconds, as a systemd service.
- **Result:** peak 87°C, no throttling events in the retest. The trade-off is about 8% lower sustained all-core speed.

## Desktop crashing at login
- **Symptom:** Hyprland segfaulted and came back in safe mode, 3 minutes after a new cursor theme was installed. The crash was in the cursor code.
- **Fix:** turned off the `hyprcursor` format and used the XCursor version of the theme.
- **Note:** the theme is the likely cause, not a proven one.

## Flat-sounding speakers
- Added an EasyEffects preset (equaliser, bass, compressor, limiter) that loads only for the built-in speakers, with a high-pass at 90 Hz to avoid distorting the small drivers.
