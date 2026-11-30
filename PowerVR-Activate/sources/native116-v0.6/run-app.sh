#!/system/bin/sh
set -eu
BB=/system/bin/busybox
BASE=/mnt/mmc/CFW/PowerVR
if [ "$#" -lt 1 ];then echo 'Usage: run-app.sh /absolute/path/application [args]' >&2;exit 2;fi
PROGRAM=$1;shift
APP=$(cd "$($BB dirname "$PROGRAM")";pwd)
if [ ! -f "$BASE/ABI-ID" ] || [ "$($BB cat "$BASE/ABI-ID")" != rg35xx-pvr-hf-time32-v1 ];then
 echo 'Требуется PowerVR-Activate Native116 v0.6 (glibc/hard-float/time32).' >&2;exit 3
fi
waited=0
while [ ! -c /dev/dri/card0 ] || ! $BB grep -q 'PowerVR READY' "$BASE/logs/start.log" 2>/dev/null;do
 [ "$waited" -lt 15 ] || { echo 'PowerVR не готов: проверьте CFW/PowerVR/logs/start.log' >&2;exit 4; }
 $BB sleep 1;waited=$((waited+1))
done
mkdir -p "$APP/Saves" "$APP/Logs"
cd "$APP"
unset LD_PRELOAD LD_AUDIT
export LD_LIBRARY_PATH="$BASE/runtime:$APP/lib"
export SDL_VIDEODRIVER=rg35xx SDL_AUDIODRIVER=alsa
export SDL_EVDEV_DEVICES=4:/dev/input/event0 SDL_JOYSTICK_DEVICE=/dev/input/event1
export SDL_RG35XX_MENU_QUIT=1 SDL_RG35XX_VOLUME_KEYS=1
export HOME="$APP/Saves" XDG_CONFIG_HOME="$APP/Saves" XDG_DATA_HOME="$APP/Saves"
export ALSA_CONFIG_PATH="$BASE/etc/alsa.conf" LIBGL_ES=2 LIBGL_GLES="$BASE/runtime/libGLESv2.so"
LOADER="$BASE/runtime/ld-linux-armhf.so.3"
saved="$APP/Logs/display.saved"
menu=$($BB pidof main || true)
"$LOADER" --library-path "$LD_LIBRARY_PATH" "$BASE/bin/display-state" save "$saved"
cleanup(){
 "$LOADER" --library-path "$LD_LIBRARY_PATH" "$BASE/bin/display-state" restore "$saved" || true
 [ -z "$menu" ] || kill -CONT $menu
}
trap cleanup EXIT
trap 'exit 130' INT TERM
trap '' HUP
[ -z "$menu" ] || kill -STOP $menu
"$LOADER" --library-path "$LD_LIBRARY_PATH" "$PROGRAM" "$@" > "$APP/Logs/log.txt" 2>&1
