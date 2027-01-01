# Network tuning script

I worked on this with an AI assistant (Claude Code), which did much of the analysis and scripting.

My script adjusts TCP buffers, wired ring sizes, the Wi-Fi regulatory domain and power mode, and enables `thermald`. See an [example of the settings](../configs/network-tuning.md).

Things I would point out:
- It has an `--undo` option.
- The Wi-Fi setting was the world default, which limits 5 GHz, so it sets the correct country.
- It is written for one laptop. Check the connection names and hardware before using it elsewhere.
