#!/bin/bash
# OCKM TRKR player for Knulli. Plays the first .trackermac project in
# ockmtrkr/projects through the speaker. Quit: Start + Select, or hold any
# button for 3 seconds. The log is ockmtrkr/log.txt.
HERE="$(cd "$(dirname "$0")" && pwd)/ockmtrkr"
GOVERNOR=/sys/devices/system/cpu/cpu0/cpufreq/scaling_governor

# Full CPU speed while playing: at Knulli's default (schedutil) the clock drops
# when the load is light and audio buffers overrun as it speeds up again.
PREVIOUS="$(cat "$GOVERNOR" 2>/dev/null)"
echo performance > "$GOVERNOR" 2>/dev/null

"$HERE/ockm-play" --budget rg40xxv "$HERE/projects" > "$HERE/log.txt" 2>&1

[ -n "$PREVIOUS" ] && echo "$PREVIOUS" > "$GOVERNOR" 2>/dev/null
exit 0
