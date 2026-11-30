#!/bin/sh
set -eu
APP=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$APP/Saves" "$APP/Logs"
[ ! -f "$APP/Logs/log.txt" ] || mv -f "$APP/Logs/log.txt" "$APP/Logs/log.prev.txt"
exec >"$APP/Logs/log.txt" 2>&1
ASSETS="$APP"
if [ ! -s "$ASSETS/Content/Prebaked.pak" ]; then
    ASSETS="$APP/../Jazz Jackrabbit 2"
fi
if [ ! -s "$ASSETS/Content/Prebaked.pak" ]; then
    echo 'Copy your converted Content into the PowerVR app or install the regular Jazz Jackrabbit 2 alongside it.'
    exit 2
fi
if [ ! -c /dev/dri/card0 ]; then
    echo 'PowerVR is not active. This build requires the installed native116 PowerVR v0.5 stack.'
    exit 3
fi
cd "$ASSETS"
unset LD_PRELOAD LD_AUDIT
export LD_LIBRARY_PATH="$APP/lib"
export SDL_VIDEODRIVER=dummy LANG=ru_RU.UTF-8
export JAZZ2_PVR_SURFACE="${JAZZ2_PVR_SURFACE:-320x240}"
export HOME="$APP/Saves" XDG_CONFIG_HOME="$APP/Saves" XDG_DATA_HOME="$APP/Saves"
export ALSOFT_CONF="$APP/alsoft.conf"
# ALSA treats whitespace in ALSA_CONFIG_PATH as configuration-file separators.
# Use an inherited descriptor so the installed directory may contain spaces.
exec 9<"$APP/alsa.conf"
export ALSA_CONFIG_PATH=/proc/self/fd/9
"$APP/lib/ld-linux-armhf.so.3" --library-path "$APP/lib" "$APP/jazz2" \
    /config "$APP/Saves/Jazz2.config" /max-fps:60 /gpu-workaround fixed-batch-size "$@"
