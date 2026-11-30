#!/system/bin/sh
set -eu
BB=/system/bin/busybox
APP=/mnt/mmc/.pvr-lcd-benchmark
cd "$APP"
unset LD_PRELOAD LD_AUDIT
LOADER="$APP/lib/ld-linux-armhf.so.3"
export LD_LIBRARY_PATH="$APP/lib"
mkdir -p results backends
if [ -n "$($BB pidof retroarch jazz2 2>/dev/null || true)" ];then echo 'Game running';exit 2;fi
menu=$($BB pidof main || true)
FREQ=/sys/devices/system/cpu/cpu0/cpufreq
oldmin=$($BB cat "$FREQ/scaling_min_freq")
oldmax=$($BB cat "$FREQ/scaling_max_freq")
"$LOADER" --library-path "$APP/lib" ./fbstate save results/fb-suite.saved
cleanup(){
 export LD_LIBRARY_PATH="$APP/lib"
 echo "$oldmin" > "$FREQ/scaling_min_freq"
 echo "$oldmax" > "$FREQ/scaling_max_freq"
 "$LOADER" --library-path "$APP/lib" ./fbstate restore results/fb-suite.saved || true
 [ -z "$menu" ] || kill -CONT $menu
}
trap cleanup EXIT
trap 'exit 130' INT TERM
trap '' HUP
[ -z "$menu" ] || kill -STOP $menu
echo 1008000 > "$FREQ/scaling_max_freq"
echo 1008000 > "$FREQ/scaling_min_freq"
exec >results/suite.log 2>&1
$BB uname -a
$BB sha256sum /misc/uImage
$BB cat "$FREQ/scaling_cur_freq"
echo "ORIGINAL min=$oldmin max=$oldmax"
$BB dmesg > results/dmesg-before.txt
testcase(){
 mode=$1;interval=$2;sprites=$3;seconds=$4;backend=$5
 echo "CASE backend=$backend mode=$mode interval=$interval sprites=$sprites"
 echo 1008000 > "$FREQ/scaling_max_freq"
 echo 1008000 > "$FREQ/scaling_min_freq"
 [ -z "$menu" ] || kill -STOP $menu
 $BB cat "$FREQ/scaling_cur_freq"
 export LD_LIBRARY_PATH="$APP/backends/$backend:$APP/lib"
 $BB timeout -t 15 -s KILL "$LOADER" --library-path "$LD_LIBRARY_PATH" ./lcd-bench "$mode" "$interval" "$sprites" "$seconds"
 rc=$?
 echo "CASE_EXIT=$rc"
 export LD_LIBRARY_PATH="$APP/lib"
 "$LOADER" --library-path "$APP/lib" ./fbstate restore results/fb-suite.saved
 return "$rc"
}
for backend in FLIP BLIT FRONT LINUXFB; do
 mkdir -p "backends/$backend"
 # The closed EGL blob requests this basename. Override it only in our private
 # process search path; the exact source library/hash is logged below.
 $BB cp "lib/libpvrPVR2D_${backend}WSEGL.so" "backends/$backend/libpvrPVR2D_FLIPWSEGL.so"
 $BB sha256sum "lib/libpvrPVR2D_${backend}WSEGL.so" "backends/$backend/libpvrPVR2D_FLIPWSEGL.so"
 if testcase window 2 0 3 "$backend";then
 for repeat in 1 2;do
  echo "REPEAT=$repeat"
  for sprites in 100 1000;do
   testcase window 0 "$sprites" 4 "$backend" || true
   testcase window 2 "$sprites" 4 "$backend" || true
  done
 done
 fi
done
for sprites in 100 1000;do
 for mode in cpu offscreen readback;do
 testcase "$mode" 0 "$sprites" 4 FLIP || true
 done
done
testcase window 1 1000 4 FLIP || true
$BB dmesg >results/dmesg-after.txt
echo SUITE_DONE
