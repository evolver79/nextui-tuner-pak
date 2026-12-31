#!/bin/sh
# Tuner – IPTV Player: free TV for NextUI. Data (settings, favourites, cache) lives in NextUI's user data folder.
cd "$(dirname "$0")"
# NextUI starts paks at full speed; let the CPU's clock follow the work instead (NextUI sets its own again afterwards)
GOVERNOR="$SYSTEM_PATH/bin/governor.sh"
[ -f "$GOVERNOR" ] && sh "$GOVERNOR" auto
[ -f "$LOGS_PATH/Tuner.txt" ] && mv -f "$LOGS_PATH/Tuner.txt" "$LOGS_PATH/Tuner.prev.txt"   # after a crash people open it again before they look
./tuner "$USERDATA_PATH/Tuner" "$PWD" > "$LOGS_PATH/Tuner.txt" 2>&1
