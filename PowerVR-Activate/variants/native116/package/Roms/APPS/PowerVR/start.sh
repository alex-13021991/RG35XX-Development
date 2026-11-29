#!/system/bin/sh
set -eu
BB=/system/bin/busybox
BASE=/mnt/mmc/CFW/PowerVR
[ -f "$BASE/INSTALLED" ] || exit 0
$BB mkdir -p "$BASE/logs"
exec > "$BASE/logs/start.log" 2>&1
$BB uname -a
$BB grep -q "^Linux version 3.10.37 .*#116 SMP PREEMPT" /proc/version || { echo "ERROR: native kernel #116 required"; exit 1; }
$BB grep -q 'N: Name="RG35XX Gamepad"' /proc/bus/input/devices || { echo "ERROR: RG35XX Gamepad missing"; exit 1; }
echo "Gamepad REGISTERED"
[ -r /proc/asound/card0/pcm0p/info ] || { echo "ERROR: ALSA playback device missing"; exit 1; }
echo "Audio REGISTERED"
$BB grep -q '^hdmi_compat ' /proc/modules || $BB insmod "$BASE/modules/hdmi_compat.ko"
$BB grep -q '^drm ' /proc/modules || $BB insmod "$BASE/modules/drm.ko"
$BB grep -q '^pvrsrvkm ' /proc/modules || $BB insmod "$BASE/modules/pvrsrvkm.ko"
if ! $BB grep -q 'System Version String: SGX' /proc/pvr/version; then
 "$BASE/runtime/ld-linux-armhf.so.3" --library-path "$BASE/runtime" "$BASE/runtime/pvrsrvctl" --start --no-module
fi
$BB cat /proc/pvr/version
$BB ls -l /dev/dri/card0
echo 'PowerVR READY'
