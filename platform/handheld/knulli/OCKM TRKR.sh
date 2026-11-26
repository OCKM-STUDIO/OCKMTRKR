#!/bin/bash
# OCKM TRKR for Knulli. Opens the first .trkr project in ockmtrkr/projects,
# or a new project if there is none. Quit from the Menu key, or hold
# Start + Select for two seconds. The log is ockmtrkr/log.txt.
HERE="$(cd "$(dirname "$0")" && pwd)/ockmtrkr"
GOVERNOR=/sys/devices/system/cpu/cpu0/cpufreq/scaling_governor

# Full CPU speed while running: at Knulli's default (schedutil) the clock drops
# when the load is light and audio buffers overrun as it speeds up again.
PREVIOUS="$(cat "$GOVERNOR" 2>/dev/null)"
echo performance > "$GOVERNOR" 2>/dev/null

# Knulli's SDL2 has only the ALSA driver; on the RG40XXV the speaker is heard
# through "sysdefault:CARD=audiocodec" (tested 24 November 2026).
export AUDIODEV="${AUDIODEV:-sysdefault:CARD=audiocodec}"

# Samples live in one folder on the card, easy to reach over the network share.
SAMPLES=/userdata/samples
mkdir -p "$SAMPLES"

"$HERE/ockm-trkr" --budget rg40xxv --samples "$SAMPLES" "$HERE/projects" > "$HERE/log.txt" 2>&1

[ -n "$PREVIOUS" ] && echo "$PREVIOUS" > "$GOVERNOR" 2>/dev/null
exit 0
