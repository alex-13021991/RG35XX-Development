#!/system/bin/sh
set -u
BB=/system/bin/busybox
export PATH=/system/bin:/system/xbin:/bin:/usr/bin:/sbin:/usr/sbin
APP=/mnt/mmc/.jazz2-powervr/app
SURFACE=${1:-640x480}
ASSETS='/mnt/SDCARD/Roms/PORTS/Jazz Jackrabbit 2'
if [ ! -s "$ASSETS/Content/Prebaked.pak" ]; then
    echo 'Original converted Content not found'; exit 2
fi
if $BB pidof jazz2 >/dev/null 2>&1; then
    echo 'Another Jazz2 instance is running'; exit 3
fi
if $BB pidof retroarch >/dev/null 2>&1; then
    echo 'RetroArch is running; return to menu first'; exit 3
fi
mkdir -p "$APP/Saves" "$APP/Logs"
main=$($BB pidof main)
watch=''
cleanup() {
    [ -z "$watch" ] || kill "$watch" 2>/dev/null
    for pid in $main; do kill -CONT "$pid" 2>/dev/null; done
}
trap cleanup EXIT HUP INT TERM
for pid in $main; do kill -STOP "$pid"; done
cd "$ASSETS" || exit 2
unset LD_PRELOAD LD_AUDIT
export LD_LIBRARY_PATH="$APP/lib"
export SDL_VIDEODRIVER=dummy LANG=ru_RU.UTF-8 JAZZ2_RESOLUTION=640x480
export HOME="$APP/Saves" XDG_CONFIG_HOME="$APP/Saves" XDG_DATA_HOME="$APP/Saves"
export ALSOFT_CONF="$APP/alsoft.conf" ALSA_CONFIG_PATH="$APP/alsa.conf"
export JAZZ2_PVR_SURFACE="$SURFACE"
export JAZZ2_PVR_CAPTURE="$APP/Logs/frame-$SURFACE.rgba"
"$APP/lib/ld-linux-armhf.so.3" --library-path "$APP/lib" "$APP/jazz2" \
    /config "$APP/Saves/Jazz2.config" /max-fps:30 /gpu-workaround fixed-batch-size /level prince/01_castle1 \
    > "$APP/Logs/hardware.log" 2>&1 &
game=$!
(
    $BB sleep 45
    kill -INT "$game" 2>/dev/null
    $BB sleep 8
    kill -TERM "$game" 2>/dev/null
    $BB sleep 3
    kill -KILL "$game" 2>/dev/null
) &
watch=$!
wait "$game"
rc=$?
echo "GAME_EXIT=$rc" >> "$APP/Logs/hardware.log"
echo "GAME_EXIT=$rc"
exit "$rc"
