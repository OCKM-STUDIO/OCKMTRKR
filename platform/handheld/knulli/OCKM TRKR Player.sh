#!/bin/bash
# OCKM TRKR player for Knulli. Plays the first .trackermac project in
# ockmtrkr/projects through the speaker. Quit: the menu key, Start + Select,
# or hold any button for 2 seconds. The log is ockmtrkr/log.txt.
HERE="$(cd "$(dirname "$0")" && pwd)/ockmtrkr"
GOVERNOR=/sys/devices/system/cpu/cpu0/cpufreq/scaling_governor

# Full CPU speed while playing: at Knulli's default (schedutil) the clock drops
# when the load is light and audio buffers overrun as it speeds up again.
PREVIOUS="$(cat "$GOVERNOR" 2>/dev/null)"
echo performance > "$GOVERNOR" 2>/dev/null

# Knulli's SDL2 only has the ALSA driver. On the RG40XXV (tested 24 November
# 2026) its "default", "pipewire" and "pulse" outputs open but stay silent;
# the speaker chip is heard through "sysdefault:CARD=audiocodec" (used here, as
# it names the chip rather than its card number) or "plughw:0,0". If it's busy,
# ockm-play falls back to the default output and says so in the log.
export AUDIODEV="${AUDIODEV:-sysdefault:CARD=audiocodec}"

# --seconds 600: while this is a test player, stop by itself after 10 minutes.
"$HERE/ockm-play" --budget rg40xxv --seconds 600 "$HERE/projects" > "$HERE/log.txt" 2>&1

[ -n "$PREVIOUS" ] && echo "$PREVIOUS" > "$GOVERNOR" 2>/dev/null
exit 0
