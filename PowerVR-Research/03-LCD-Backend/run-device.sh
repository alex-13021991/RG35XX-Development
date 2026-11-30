#!/system/bin/sh
set -eu
BB=/system/bin/busybox
APP=/mnt/mmc/.pvr-lcd-benchmark
cd "$APP"
unset LD_PRELOAD LD_AUDIT
export LD_LIBRARY_PATH="$APP/lib"
LOADER="$APP/lib/ld-linux-armhf.so.3"
mkdir -p "$APP/results"
if [ -n "$($BB pidof retroarch jazz2 2>/dev/null || true)" ]; then echo 'Game is running';exit 2;fi
menu=$($BB pidof main || true)
cleanup(){
 "$LOADER" --library-path "$APP/lib" "$APP/fbstate" restore "$APP/results/fb.saved" || true
 [ -z "$menu" ] || kill -CONT $menu
}
"$LOADER" --library-path "$APP/lib" "$APP/fbstate" save "$APP/results/fb.saved"
trap cleanup EXIT HUP INT TERM
[ -z "$menu" ] || kill -STOP $menu
$BB uname -a
$BB cat /sys/devices/system/cpu/cpu0/cpufreq/scaling_cur_freq || true
limit=$((${4:-5}+10))
$BB timeout -t "$limit" -s KILL "$LOADER" --library-path "$APP/lib" "$APP/lcd-bench" "${1:-window}" "${2:-0}" "${3:-100}" "${4:-5}"
